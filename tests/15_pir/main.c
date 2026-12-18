/*
 * Test 15: HC-SR505 motion sensor on PD2 (INT0).
 *
 *   first 30 s : sensor learns the room (LCD counts down), motion is ignored.
 *                PD6 (corridor LEDs) blinks meanwhile, so the wiring is checked at once.
 *   motion     -> PD6 corridor LEDs + PC4 ON, and a short chirp.
 *   no motion  -> they stay ON for LIGHT_HOLD_MS more, then OFF.
 *   LCD row 0: "Motion: YES/no"     row 1: "Light : ON/off"
 *   PC2 blinks every second = program alive.
 * The final project holds the light 60 s; 10 s here so the test is quick.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "buzzer.h"
#include "valve.h"
#include "pir.h"

#define LIGHT_HOLD_MS   10000UL

static volatile u16 msCounter = 0;
static volatile u8  lcdFlag   = 0;     /* every 250 ms */
static volatile u8  logFlag   = 0;     /* every 1 s    */

static void Tick_1ms(void)
{
    Buzzer_Tick1ms();
    msCounter++;
    if ((msCounter % 250) == 0)
    {
        lcdFlag = 1;
    }
    if (msCounter >= 1000)
    {
        msCounter = 0;
        logFlag   = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
}

int main(void)
{
    u8 motion;
    u8 light;
    u8 oldMotion = 0;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);
    DIO_SetPinValue(DIO_PORTD, DIO_PIN6, DIO_LOW);
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN6, DIO_OUTPUT);   /* MOSFET gate */

    Buzzer_Init();
    Valve_Init();                      /* keep both servos quiet at OPEN */
    Pir_Init();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    TWI_Init();
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "Motion test");

    for (;;)
    {
        motion = Pir_IsMotion();
        light  = Pir_IsActive(LIGHT_HOLD_MS);
        DIO_SetPinValue(DIO_PORTC, DIO_PIN4, light ? DIO_HIGH : DIO_LOW);

        if (!Pir_IsReady())            /* learning: blink 0.5 s on / 0.5 s off */
        {
            DIO_SetPinValue(DIO_PORTD, DIO_PIN6,
                            ((Timer0_GetMillis() / 500UL) & 1) ? DIO_HIGH : DIO_LOW);
        }
        else
        {
            DIO_SetPinValue(DIO_PORTD, DIO_PIN6, light ? DIO_HIGH : DIO_LOW);
        }

        if (motion && !oldMotion)
        {
            Buzzer_SetMode(BUZZER_CHIRP);
        }
        oldMotion = motion;

        if (logFlag)                   /* serial: raw pin level + what we decided */
        {
            u8 level;
            logFlag = 0;
            DIO_GetPinValue(DIO_PORTD, DIO_PIN2, &level);
            UART_SendString(level ? "OUT=1 " : "OUT=0 ");
            UART_SendString(Pir_IsReady() ? "" : "(learning) ");
            UART_SendString(light ? "light ON\r\n" : "light off\r\n");
        }

        if (lcdFlag)
        {
            lcdFlag = 0;
            if (!Pir_IsReady())
            {
                char row[] = "learning   s";
                u8 left = (u8)((PIR_WARMUP_MS - Timer0_GetMillis()) / 1000UL + 1);
                row[9]  = (left >= 10) ? (char)('0' + left / 10) : ' ';
                row[10] = (char)('0' + left % 10);
                LCD_WriteLine(0, row);
                LCD_WriteLine(1, "");
            }
            else
            {
                LCD_WriteLine(0, motion ? "Motion: YES" : "Motion: no");
                LCD_WriteLine(1, light  ? "Light : ON"  : "Light : off");
            }
        }
    }
}
