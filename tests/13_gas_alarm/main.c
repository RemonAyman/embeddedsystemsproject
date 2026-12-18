/*
 * Test 13: gas alarm = MQ-5 + buzzer + GAS LED + gas-valve servo working together.
 *
 * Wiring (all already on the breadboard except the servo):
 *   MQ-5  AO -> PA0            buzzer via BC547 on PB0
 *   servo orange -> PD5, red -> + rail, brown -> - rail
 *   LCD on the I2C pins (PC0/PC1)
 *
 * Behaviour:
 *   - first 60 s: MQ-5 warming up, nothing reacts (LCD counts down).
 *   - gas detected  -> valve CLOSES, buzzer FAST beeps, PC3 (GAS LED) ON.
 *                      Pressing SW now only silences the buzzer (valve stays closed).
 *   - gas gone      -> buzzer + LED stop, but the valve STAYS CLOSED (safety:
 *                      a person must check the kitchen first).
 *   - press the board switch (PB4) when there is no gas -> valve opens again.
 *   PC2 blinks every second = program alive.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "twi.h"
#include "lcd.h"
#include "analog.h"
#include "mq5.h"
#include "buzzer.h"
#include "valve.h"

static volatile u16 msCounter  = 0;
static volatile u8  scanFlag   = 0;    /* every 100 ms */
static volatile u8  secondFlag = 0;    /* every 1 s    */

static void Tick_1ms(void)
{
    Buzzer_Tick1ms();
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

int main(void)
{
    char row0[] = "Gas     valve   ";
    u8   gas;
    u8   sw;
    u8   muted = 0;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN4, DIO_INPUT_PULLUP);   /* board switch */

    Buzzer_Init();
    Valve_Init();                       /* valve starts OPEN */
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    TWI_Init();
    Analog_Init();
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "Gas alarm test");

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

        /* ---- react to gas at once (every loop, not once per second) ---- */
        gas = MQ5_GasDetected();
        DIO_GetPinValue(DIO_PORTB, DIO_PIN4, &sw);      /* 0 = switch pressed */
        if (gas)
        {
            Valve_Close(VALVE_GAS);
            DIO_SetPinValue(DIO_PORTC, DIO_PIN3, DIO_HIGH);
            if (sw == 0)
            {
                muted = 1;                               /* SW during gas = silence */
            }
            Buzzer_SetMode(muted ? BUZZER_OFF : BUZZER_FAST);
        }
        else
        {
            muted = 0;                                   /* next alarm beeps again */
            Buzzer_SetMode(BUZZER_OFF);
            DIO_SetPinValue(DIO_PORTC, DIO_PIN3, DIO_LOW);

            if (sw == 0 && Valve_IsClosed(VALVE_GAS))   /* SW after gas = reopen */
            {
                Valve_Open(VALVE_GAS);
            }
        }

        /* ---- LCD once per second ---- */
        if (secondFlag)
        {
            secondFlag = 0;

            /* row 0: "Gas  260  CLOSED" or "Gas  260  open  " */
            PutNumber(row0, 4, 4, MQ5_GetRaw());
            row0[8] = ' ';
            row0[9] = ' ';
            {
                const char *word = Valve_IsClosed(VALVE_GAS) ? "CLOSED" : "open  ";
                u8 i;
                for (i = 0; i < 6; i++)
                {
                    row0[10 + i] = word[i];
                }
            }
            LCD_WriteLine(0, row0);

            if (!MQ5_IsWarm())
            {
                char row1[] = "warming   s     ";
                PutNumber(row1, 8, 2, (u16)((MQ5_WARMUP_MS - Timer0_GetMillis()) / 1000UL + 1));
                LCD_WriteLine(1, row1);
            }
            else if (gas)
            {
                LCD_WriteLine(1, "GAS DETECTED!");
            }
            else if (Valve_IsClosed(VALVE_GAS))
            {
                LCD_WriteLine(1, "Safe: press SW");
            }
            else
            {
                LCD_WriteLine(1, "OK");
            }
        }
    }
}
