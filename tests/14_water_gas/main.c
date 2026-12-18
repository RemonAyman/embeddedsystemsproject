/*
 * Test 14: water-leak protection added next to the gas protection (test 13).
 *
 * Wiring (gas parts unchanged):
 *   leak probe: one wire -> PD3, other wire -> - rail
 *   1 MOhm PD3 -> + rail, 100 nF PD3 -> - rail
 *   water servo: orange -> PD4, red -> + rail, brown -> - rail
 *
 * Behaviour:
 *   gas   -> gas valve (PD5) closes, PC3 ON, buzzer FAST
 *   water -> water valve (PD4) closes, PC4 ON, buzzer SLOW
 *   both  -> both valves closed, buzzer FAST (gas has priority)
 *   SW while an alarm is on  -> buzzer silenced (valves stay closed)
 *   SW when all is clear     -> every closed valve opens again
 *
 *   LCD row 0: "Gas  260  open  "     row 1: "Water dry open  "
 *   PC2 blinks every second = program alive.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "analog.h"
#include "mq5.h"
#include "leak.h"
#include "buzzer.h"
#include "valve.h"

static volatile u16 msCounter  = 0;
static volatile u8  scanFlag   = 0;    /* every 100 ms */
static volatile u8  secondFlag = 0;    /* every 1 s    */

static void Tick_1ms(void)
{
    Buzzer_Tick1ms();
    Leak_Tick1ms();
    msCounter++;
    if ((msCounter % 100) == 0)
    {
        scanFlag = 1;
    }
    if (msCounter >= 1000)
    {
        msCounter  = 0;
        secondFlag = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
}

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

/* Copy 'word' into text starting at pos (no terminating 0) */
static void PutWord(char *text, u8 pos, const char *word)
{
    while (*word != 0)
    {
        text[pos] = *word;
        pos++;
        word++;
    }
}

int main(void)
{
    char row0[] = "Gas             ";   /* 16 characters */
    char row1[] = "Water           ";
    u8   gas;
    u8   wet;
    u8   sw;
    u8   muted = 0;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);   /* GAS LED */
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);   /* H2O LED */
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN4, DIO_INPUT_PULLUP);   /* board switch */

    Buzzer_Init();
    Valve_Init();                       /* both valves start OPEN */
    Leak_Init();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    TWI_Init();
    Analog_Init();
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "Gas+water test");

    for (;;)
    {
        if (scanFlag)
        {
            scanFlag = 0;
            Analog_StartScan();
        }

        if (!Analog_Ready())
        {
            continue;
        }

        /* ---- react at once ---- */
        gas = MQ5_GasDetected();
        wet = Leak_IsWet();
        DIO_GetPinValue(DIO_PORTB, DIO_PIN4, &sw);      /* 0 = switch pressed */

        if (gas)
        {
            Valve_Close(VALVE_GAS);
        }
        if (wet)
        {
            Valve_Close(VALVE_WATER);
        }
        DIO_SetPinValue(DIO_PORTC, DIO_PIN3, gas ? DIO_HIGH : DIO_LOW);
        DIO_SetPinValue(DIO_PORTC, DIO_PIN4, wet ? DIO_HIGH : DIO_LOW);

        if (gas || wet)
        {
            if (sw == 0)
            {
                muted = 1;                               /* SW during alarm = silence */
            }
            if (muted)
            {
                Buzzer_SetMode(BUZZER_OFF);
            }
            else
            {
                Buzzer_SetMode(gas ? BUZZER_FAST : BUZZER_SLOW);   /* gas first */
            }
        }
        else
        {
            muted = 0;                                   /* next alarm beeps again */
            Buzzer_SetMode(BUZZER_OFF);
            if (sw == 0)                                 /* SW when clear = reopen */
            {
                Valve_Open(VALVE_GAS);
                Valve_Open(VALVE_WATER);
            }
        }

        /* ---- LCD once per second ---- */
        if (secondFlag)
        {
            secondFlag = 0;

            if (!MQ5_IsWarm())
            {
                PutWord(row0, 4, "warming   s ");
                PutNumber(row0, 12, 2, (u16)((MQ5_WARMUP_MS - Timer0_GetMillis()) / 1000UL + 1));
            }
            else
            {
                PutWord(row0, 4, "      ");
                PutNumber(row0, 4, 4, MQ5_GetRaw());
                PutWord(row0, 10, Valve_IsClosed(VALVE_GAS) ? "CLOSED" : "open  ");
            }
            LCD_WriteLine(0, row0);

            PutWord(row1, 6, wet ? "WET " : "dry ");
            PutWord(row1, 10, Valve_IsClosed(VALVE_WATER) ? "CLOSED" : "open  ");
            LCD_WriteLine(1, row1);

            /* same state on the serial port: "gas  350 base  345 | row0 | row1" */
            {
                char number[] = "     ";
                PutNumber(number, 0, 5, MQ5_GetRaw());
                UART_SendString("gas");
                UART_SendString(number);
                PutNumber(number, 0, 5, MQ5_GetBaseline());
                UART_SendString(" base");
                UART_SendString(number);
                UART_SendString(gas ? " GAS | " : " | ");
                UART_SendString(row0);
                UART_SendString(" | ");
                UART_SendString(row1);
                UART_SendString("\r\n");
            }
        }
    }
}
