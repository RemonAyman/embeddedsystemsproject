/*
 * APP — Smart Home final program (ATmega32 @ 16 MHz).
 *
 * Build + burn:  .\firmware\build.ps1 -Main firmware\APP\main.c
 *
 * What the house does (priority: gas > water > intruder > irrigation > lighting):
 *   GAS      MQ-5 (PA0) above its clean-air baseline -> gas valve closes (PD5),
 *            GAS LED (PC3), buzzer FAST, message to the phone.
 *   WATER    leak probe (PD3/INT1) wet -> water valve closes (PD4), H2O LED (PC4),
 *            pump stopped, buzzer SLOW, message to the phone.
 *            Valves stay CLOSED after the danger is gone (safety), until MODE or 'R'.
 *   INTRUDER Away mode: after a 30 s exit delay, any motion (PIR PD2/INT0) is an
 *            intruder: buzzer CONTINUOUS, corridor LEDs flash, message to the phone.
 *   IRRIGATE soil sensor (PA2, powered from PB3 only while measuring) dry ->
 *            pump (PB1) runs max 10 s, then the water gets 60 s to soak in.
 *   LIGHTS   corridor LEDs (PD6) ON while motion + 60 s (Home mode).
 *            garden lamps (PD7, PWM) fade ON when the LDR (PA1) says night,
 *            dimmed between 00:00 and 06:00 (time from the DS3231 clock).
 *
 * MODE button (PB2/INT2; board SW on PB4 is wired to it), one press:
 *   1. intruder alarm on      -> alarm off, back to HOME
 *   2. gas/water alarm beeping -> buzzer silenced (valves stay closed)
 *   3. a valve closed, all clear -> valves open again
 *   4. otherwise              -> HOME <-> AWAY
 *
 * Phone (HC-06 on the UART, 9600) - send one letter:
 *   S status   A away   H home   M mute   R reopen valves   P water the garden now
 *
 * Status LEDs: PC2 OK (blinks = program alive), PC3 GAS, PC4 H2O, PC5 PUMP, PC6 AWAY
 *              (PC6 blinks during the exit delay).
 *
 * Timing: Timer0 gives a 1 ms interrupt. It only counts and sets flags; all the
 * decisions run in the main loop. Sensors that change suddenly (PIR, leak, button)
 * use external interrupts, analog sensors are scanned by the ADC interrupt.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "timer2.h"
#include "exti.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "rtc.h"
#include "analog.h"
#include "mq5.h"
#include "leak.h"
#include "pir.h"
#include "buzzer.h"
#include "valve.h"

/* ------------------------------------------------------------------ settings */
#define CORRIDOR_HOLD_MS    60000UL   /* corridor light stays on after motion  */
#define EXIT_DELAY_MS       30000UL   /* time to leave after choosing AWAY     */

#define LIGHT_NIGHT         120       /* LDR below this = night (measured)     */
#define LIGHT_DAY           180       /* LDR above this = day                  */
#define GARDEN_FULL         255       /* PWM duty in the evening               */
#define GARDEN_DIM          60        /* PWM duty from 00:00 to 06:00          */

#define SOIL_DRY            750       /* soil above this = dry (air ~1000)     */
#define SOIL_WET            650       /* soil below this = wet enough (water ~500) */
#define SOIL_PERIOD_MS      5000UL    /* one soil measurement every 5 s        */
#define SOIL_ON_MS          600UL     /* sensor powered this long per measurement */
#define PUMP_MAX_MS         10000UL   /* one watering never runs longer        */
#define PUMP_REST_MS        60000UL   /* wait after watering (water soaks in)  */
#define PUMP_MANUAL_MS      5000UL    /* 'P' from the phone                    */

#define DEBOUNCE_MS         30UL      /* MODE button                           */
#define LOCKOUT_MS          300UL

/* ------------------------------------------------------------------ pins */
#define PIN_PUMP        DIO_PORTB, DIO_PIN1
#define PIN_SOIL_POWER  DIO_PORTB, DIO_PIN3
#define PIN_MODE        DIO_PORTB, DIO_PIN2
#define PIN_CORRIDOR    DIO_PORTD, DIO_PIN6
#define LED_OK          DIO_PORTC, DIO_PIN2
#define LED_GAS         DIO_PORTC, DIO_PIN3
#define LED_H2O         DIO_PORTC, DIO_PIN4
#define LED_PUMP        DIO_PORTC, DIO_PIN5
#define LED_AWAY        DIO_PORTC, DIO_PIN6

/* ------------------------------------------------------------------ state */
#define MODE_HOME   0
#define MODE_AWAY   1

/* flags set by the 1 ms timer interrupt, cleared by the main loop */
static volatile u16 msCounter  = 0;
static volatile u8  fadeFlag   = 0;     /* every 4 ms   */
static volatile u8  scanFlag   = 0;     /* every 100 ms */
static volatile u8  fastFlag   = 0;     /* every 250 ms */
static volatile u8  secondFlag = 0;     /* every 1 s    */

/* MODE button: the interrupt only remembers when the edge came */
static volatile u8  modeEdge   = 0;
static volatile u32 modeEdgeMs = 0;

static u8  mode         = MODE_HOME;
static u32 awaySinceMs  = 0;            /* when AWAY was chosen        */
static u8  intruder     = 0;            /* latched until MODE / 'H'    */
static u8  gas          = 0;
static u8  wet          = 0;
static u8  oldGas       = 0;
static u8  oldWet       = 0;
static u8  muted        = 0;            /* buzzer silenced for this alarm */

static u16 soil         = 0;            /* last soil reading, 0 = none yet */
static u32 soilStartMs  = 0;
static u8  soilPowered  = 0;
static u8  pumpOn       = 0;
static u32 pumpStartMs  = 0;
static u32 pumpLimitMs  = 0;
static u32 pumpStopMs   = 0;
static u8  pumpEverRan  = 0;

static u8  night        = 0;
static u8  gardenDuty   = 0;            /* what the PWM outputs now  */
static u8  gardenTarget = 0;            /* where the fade is going   */

static RTC_Time now;
static u8  clockOk      = 0;
static u8  lcdPage      = 0;

/* ------------------------------------------------------------------ interrupts */
static void Tick_1ms(void)
{
    Buzzer_Tick1ms();
    Leak_Tick1ms();

    msCounter++;
    if ((msCounter % 4) == 0)   { fadeFlag = 1; }
    if ((msCounter % 100) == 0) { scanFlag = 1; }
    if ((msCounter % 250) == 0) { fastFlag = 1; }
    if (msCounter >= 1000)
    {
        msCounter  = 0;
        secondFlag = 1;
    }
}

static void Mode_OnEdge(void)
{
    if (!modeEdge)
    {
        modeEdge   = 1;
        modeEdgeMs = Timer0_GetMillis();
    }
}

/* ------------------------------------------------------------------ text helpers */
/* Write 'value' right-aligned in 'width' characters at text[pos] */
static void PutNumber(char *text, u8 pos, u8 width, u16 value)
{
    u8 i = width;
    while (i > 0)
    {
        i--;
        text[pos + i] = (value > 0 || i == width - 1) ? (char)('0' + value % 10) : ' ';
        value /= 10;
    }
}

/* Two digits with a leading zero ("07") */
static void Put2(char *text, u8 pos, u8 value)
{
    text[pos]     = (char)('0' + value / 10);
    text[pos + 1] = (char)('0' + value % 10);
}

static void PutWord(char *text, u8 pos, const char *word)
{
    while (*word != 0)
    {
        text[pos] = *word;
        pos++;
        word++;
    }
}

/* One message line to the phone. Dropped if the send buffer is too full
   (never waits), so a message burst can not slow the alarms down. */
static void Notify(const char *text)
{
    u8 len = 0;
    while (text[len] != 0) { len++; }
    if (UART_TxFree() >= (u8)(len + 2))
    {
        UART_SendString(text);
        UART_SendString("\r\n");
    }
}

/* ------------------------------------------------------------------ actions */
static void Pump_Start(u32 limitMs)
{
    if (!pumpOn)
    {
        pumpOn      = 1;
        pumpEverRan = 1;
        pumpStartMs = Timer0_GetMillis();
        pumpLimitMs = limitMs;
        DIO_SetPinValue(PIN_PUMP, DIO_HIGH);
        DIO_SetPinValue(LED_PUMP, DIO_HIGH);
        Notify("Pump ON");
    }
}

static void Pump_Stop(void)
{
    if (pumpOn)
    {
        pumpOn     = 0;
        pumpStopMs = Timer0_GetMillis();
        DIO_SetPinValue(PIN_PUMP, DIO_LOW);
        DIO_SetPinValue(LED_PUMP, DIO_LOW);
        Notify("Pump off");
    }
}

static void SetMode(u8 newMode)
{
    mode     = newMode;
    intruder = 0;
    if (mode == MODE_AWAY)
    {
        awaySinceMs = Timer0_GetMillis();
        Notify("Mode AWAY (armed in 30 s)");
    }
    else
    {
        Notify("Mode HOME");
    }
}

static u8 IsArmed(void)
{
    return (mode == MODE_AWAY) &&
           ((Timer0_GetMillis() - awaySinceMs) >= EXIT_DELAY_MS);
}

static void ReopenValves(void)
{
    if (!gas && !wet && (Valve_IsClosed(VALVE_GAS) || Valve_IsClosed(VALVE_WATER)))
    {
        Valve_Open(VALVE_GAS);
        Valve_Open(VALVE_WATER);
        Notify("Valves open");
    }
}

static void SendStatus(void)
{
    /* "G 370 L 285 S1002 | HOME | pump off | valves G open W open | 14:05" */
    char line[] = "G     L     S     | HOME | pump off | gas open | water open | --:--";
    PutNumber(line, 1, 4, MQ5_GetRaw());
    PutNumber(line, 7, 4, Analog_Get(ANALOG_LIGHT));
    PutNumber(line, 13, 4, soil);
    PutWord(line, 20, (mode == MODE_AWAY) ? "AWAY" : "HOME");
    PutWord(line, 32, pumpOn ? "ON " : "off");
    PutWord(line, 42, Valve_IsClosed(VALVE_GAS) ? "SHUT" : "open");
    PutWord(line, 55, Valve_IsClosed(VALVE_WATER) ? "SHUT" : "open");
    if (clockOk)
    {
        Put2(line, 62, now.hours);
        Put2(line, 65, now.minutes);
    }
    Notify(line);
}

/* While the gas reading is above normal, tell the phone every second how far
   it is from the alarm: "Gas 450 (normal 370, alarm at 520)". */
static void ReportGas(void)
{
    u16  raw  = MQ5_GetRaw();
    u16  base = MQ5_GetBaseline();
    char line[] = "Gas      (normal     , alarm at     )";

    if (!MQ5_IsWarm() || (base == 0) || (raw < base + 40))
    {
        return;
    }
    PutNumber(line, 4, 4, raw);
    PutNumber(line, 17, 4, base);
    PutNumber(line, 32, 4, (u16)(base + MQ5_DELTA_ON));
    Notify(line);
}

/* ------------------------------------------------------------------ inputs */
static void HandleModeButton(void)
{
    u8 level;

    if (!modeEdge || ((Timer0_GetMillis() - modeEdgeMs) < DEBOUNCE_MS))
    {
        return;
    }
    DIO_GetPinValue(PIN_MODE, &level);
    modeEdge = 0;
    if (level != 0)
    {
        return;                                  /* only a bounce, not a press */
    }
    {
        static u32 lastPressMs = 0;
        if ((Timer0_GetMillis() - lastPressMs) < LOCKOUT_MS)
        {
            return;
        }
        lastPressMs = Timer0_GetMillis();
    }

    if (intruder)
    {
        SetMode(MODE_HOME);                      /* disarm */
    }
    else if ((gas || wet) && !muted)
    {
        muted = 1;
        Notify("Buzzer muted");
    }
    else if (!gas && !wet && (Valve_IsClosed(VALVE_GAS) || Valve_IsClosed(VALVE_WATER)))
    {
        ReopenValves();
    }
    else
    {
        SetMode((mode == MODE_HOME) ? MODE_AWAY : MODE_HOME);
    }
    if (!gas && !wet)
    {
        Buzzer_SetMode(BUZZER_CHIRP);            /* feedback beep */
    }
}

static void HandlePhone(void)
{
    u8 c;

    while (UART_ReadByte(&c) == E_OK)
    {
        if ((c >= 'a') && (c <= 'z'))
        {
            c = (u8)(c - 'a' + 'A');             /* accept small letters too */
        }
        switch (c)
        {
            case 'S': SendStatus(); break;
            case 'A': SetMode(MODE_AWAY); break;
            case 'H': SetMode(MODE_HOME); break;
            case 'M': if (gas || wet || intruder) { muted = 1; Notify("Buzzer muted"); } break;
            case 'R': ReopenValves(); break;
            case 'P':
                if (!gas && !wet) { Pump_Start(PUMP_MANUAL_MS); }
                else              { Notify("Pump blocked: alarm"); }
                break;
            case '\r':
            case '\n':
            case ' ':
                break;
            default:
                Notify("Use S A H M R P");
                break;
        }
    }
}

/* ------------------------------------------------------------------ the 5 jobs */
static void Job_Safety(void)                     /* gas + water, highest priority */
{
    gas = MQ5_GasDetected();
    wet = Leak_IsWet();

    if (gas) { Valve_Close(VALVE_GAS); }
    if (wet) { Valve_Close(VALVE_WATER); }
    DIO_SetPinValue(LED_GAS, gas ? DIO_HIGH : DIO_LOW);
    DIO_SetPinValue(LED_H2O, wet ? DIO_HIGH : DIO_LOW);

    if (gas && !oldGas) { muted = 0; Notify("ALARM: GAS LEAK - gas valve closed"); }
    if (!gas && oldGas) { Notify("Gas cleared (valve stays closed: press MODE or R)"); }
    if (wet && !oldWet) { muted = 0; Notify("ALARM: WATER LEAK - water valve closed"); }
    if (!wet && oldWet) { Notify("Water cleared (valve stays closed: press MODE or R)"); }
    oldGas = gas;
    oldWet = wet;

    if (gas || wet)
    {
        Pump_Stop();                             /* no irrigation during a leak */
    }
}

static void Job_Intruder(void)
{
    if (IsArmed() && !intruder && Pir_IsMotion())
    {
        intruder = 1;
        muted    = 0;
        Notify("ALARM: INTRUDER in the corridor!");
    }
}

static void Job_Buzzer(void)                     /* one buzzer, highest alarm wins */
{
    u8 want = BUZZER_OFF;

    if (!muted)
    {
        if (gas)           { want = BUZZER_FAST; }
        else if (wet)      { want = BUZZER_SLOW; }
        else if (intruder) { want = BUZZER_CONTINUOUS; }
    }
    if (want != BUZZER_OFF)
    {
        if (Buzzer_GetMode() != want) { Buzzer_SetMode(want); }
    }
    else if (Buzzer_GetMode() != BUZZER_CHIRP)   /* let a feedback beep finish */
    {
        Buzzer_SetMode(BUZZER_OFF);
    }
    if (!gas && !wet && !intruder)
    {
        muted = 0;                               /* the next alarm beeps again */
    }
}

static void Job_Irrigation(void)
{
    u32 t = Timer0_GetMillis();

    /* soil sensor power cycle: ON for SOIL_ON_MS every SOIL_PERIOD_MS */
    if (!soilPowered && ((t - soilStartMs) >= SOIL_PERIOD_MS))
    {
        soilPowered = 1;
        soilStartMs = t;
        DIO_SetPinValue(PIN_SOIL_POWER, DIO_HIGH);
    }
    else if (soilPowered && ((t - soilStartMs) >= SOIL_ON_MS))
    {
        soil        = Analog_Get(ANALOG_SOIL);   /* average of the last 4 powered scans */
        soilPowered = 0;
        DIO_SetPinValue(PIN_SOIL_POWER, DIO_LOW);
    }

    if (pumpOn)
    {
        if (((t - pumpStartMs) >= pumpLimitMs) ||
            ((pumpLimitMs == PUMP_MAX_MS) && (soil != 0) && (soil < SOIL_WET)))
        {
            Pump_Stop();
        }
    }
    else if (!gas && !wet && !intruder && (soil > SOIL_DRY) &&
             (!pumpEverRan || ((t - pumpStopMs) >= PUMP_REST_MS)))
    {
        Pump_Start(PUMP_MAX_MS);
    }
}

static void Job_Lights(void)
{
    u16 light = Analog_Get(ANALOG_LIGHT);

    /* corridor */
    if (intruder)
    {
        DIO_TogglePin(PIN_CORRIDOR);             /* flash (called every 250 ms) */
    }
    else if (mode == MODE_HOME)
    {
        DIO_SetPinValue(PIN_CORRIDOR, Pir_IsActive(CORRIDOR_HOLD_MS) ? DIO_HIGH : DIO_LOW);
    }
    else
    {
        DIO_SetPinValue(PIN_CORRIDOR, DIO_LOW);  /* away: nobody needs the light */
    }

    /* garden */
    if (light < LIGHT_NIGHT)     { night = 1; }
    else if (light > LIGHT_DAY)  { night = 0; }

    if (!night)
    {
        gardenTarget = 0;
    }
    else if (clockOk && (now.hours < 6))
    {
        gardenTarget = GARDEN_DIM;               /* after midnight: save energy */
    }
    else
    {
        gardenTarget = GARDEN_FULL;
    }

    /* AWAY LED: blinks while the exit delay runs, steady when armed */
    if (mode == MODE_AWAY)
    {
        if (IsArmed()) { DIO_SetPinValue(LED_AWAY, DIO_HIGH); }
        else           { DIO_TogglePin(LED_AWAY); }
    }
    else
    {
        DIO_SetPinValue(LED_AWAY, DIO_LOW);
    }
}

static void FadeGarden(void)                     /* one step every 4 ms: ~1 s fade */
{
    if (gardenDuty < gardenTarget)      { gardenDuty++; Timer2_SetDuty(gardenDuty); }
    else if (gardenDuty > gardenTarget) { gardenDuty--; Timer2_SetDuty(gardenDuty); }
}

/* ------------------------------------------------------------------ LCD */
static void UpdateLcd(void)
{
    char row0[] = "                ";
    char row1[] = "                ";
    u32  t      = Timer0_GetMillis();

    /* row 0: the most important thing right now */
    if (gas)                 { PutWord(row0, 0, "GAS LEAK!"); }
    else if (wet)            { PutWord(row0, 0, "WATER LEAK!"); }
    else if (intruder)       { PutWord(row0, 0, "INTRUDER!"); }
    else
    {
        PutWord(row0, 0, (mode == MODE_AWAY) ? "AWAY" : "HOME");
        if ((mode == MODE_AWAY) && !IsArmed())
        {
            PutWord(row0, 5, "arm in");
            PutNumber(row0, 12, 2, (u16)((EXIT_DELAY_MS - (t - awaySinceMs)) / 1000UL + 1));
            row0[14] = 's';
        }
        else if (clockOk)
        {
            Put2(row0, 8, now.hours);
            row0[10] = ':';
            Put2(row0, 11, now.minutes);
            row0[13] = ':';
            Put2(row0, 14, now.seconds);
        }
    }

    /* row 1: pages that change every 3 s */
    switch (lcdPage / 3)
    {
        case 0:
            if (!MQ5_IsWarm())
            {
                PutWord(row1, 0, "Gas warming");
                PutNumber(row1, 12, 2, (u16)((MQ5_WARMUP_MS - t) / 1000UL + 1));
                row1[14] = 's';
            }
            else
            {
                PutWord(row1, 0, "Gas");
                PutNumber(row1, 4, 4, MQ5_GetRaw());
                PutWord(row1, 9, "Lt");
                PutNumber(row1, 12, 4, Analog_Get(ANALOG_LIGHT));
            }
            break;
        case 1:
            PutWord(row1, 0, "Soil");
            PutNumber(row1, 5, 4, soil);
            if (pumpOn)                { PutWord(row1, 10, "PUMP"); }
            else if (soil > SOIL_DRY)  { PutWord(row1, 10, "dry"); }
            else                       { PutWord(row1, 10, "ok"); }
            break;
        default:
            PutWord(row1, 0, "Valve G");
            PutWord(row1, 7, Valve_IsClosed(VALVE_GAS) ? "X" : "o");
            PutWord(row1, 9, "W");
            PutWord(row1, 10, Valve_IsClosed(VALVE_WATER) ? "X" : "o");
            PutWord(row1, 12, night ? "nite" : "day");
            break;
    }
    lcdPage++;
    if (lcdPage >= 9) { lcdPage = 0; }

    LCD_WriteLine(0, row0);
    LCD_WriteLine(1, row1);
}

/* ------------------------------------------------------------------ main */
int main(void)
{
    /* outputs that drive loads start LOW (pump, soil power, corridor) */
    DIO_SetPinValue(PIN_PUMP, DIO_LOW);
    DIO_SetPinDirection(PIN_PUMP, DIO_OUTPUT);
    DIO_SetPinValue(PIN_SOIL_POWER, DIO_LOW);
    DIO_SetPinDirection(PIN_SOIL_POWER, DIO_OUTPUT);
    DIO_SetPinValue(PIN_CORRIDOR, DIO_LOW);
    DIO_SetPinDirection(PIN_CORRIDOR, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN7, DIO_OUTPUT);          /* OC2 garden PWM */

    DIO_SetPinDirection(LED_OK,   DIO_OUTPUT);
    DIO_SetPinDirection(LED_GAS,  DIO_OUTPUT);
    DIO_SetPinDirection(LED_H2O,  DIO_OUTPUT);
    DIO_SetPinDirection(LED_PUMP, DIO_OUTPUT);
    DIO_SetPinDirection(LED_AWAY, DIO_OUTPUT);

    DIO_SetPinDirection(PIN_MODE, DIO_INPUT_PULLUP);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN4, DIO_INPUT_PULLUP);    /* board SW, wired to PB2 */

    Buzzer_Init();
    Valve_Init();                  /* both valves start OPEN */
    Leak_Init();                   /* INT1 */
    Pir_Init();                    /* INT0 */
    EXTI_SetCallback(EXTI_INT2, Mode_OnEdge);
    EXTI_Init(EXTI_INT2, EXTI_FALLING);
    Timer2_InitPwm();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    TWI_Init();
    Analog_Init();
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "  Smart Home");
    LCD_WriteLine(1, "  starting...");
    clockOk = (RTC_Init() == E_OK);
    Notify("Smart Home ready. Send S A H M R P");

    for (;;)
    {
        if (scanFlag)
        {
            scanFlag = 0;
            Analog_StartScan();
        }
        if (fadeFlag)
        {
            fadeFlag = 0;
            FadeGarden();
        }

        HandleModeButton();
        HandlePhone();

        if (!Analog_Ready())
        {
            continue;                            /* first readings not there yet */
        }

        Job_Safety();
        Job_Intruder();
        Job_Buzzer();
        Job_Irrigation();

        if (fastFlag)
        {
            fastFlag = 0;
            Job_Lights();
        }

        if (secondFlag)
        {
            secondFlag = 0;
            DIO_TogglePin(LED_OK);
            clockOk = (RTC_GetTime(&now) == E_OK);
            UpdateLcd();
            ReportGas();
        }
    }
}
