/*
 * Test 17: water-leak protection alone (the gas sensor may be unplugged).
 *   leak probe -> PD3 (with pull-up + 100 nF), water servo -> PD4
 *   water      -> valve closes, PC4 ON, buzzer SLOW
 *   dry + SW   -> valve opens again (it stays closed until SW, for safety)
 *   SW while wet -> buzzer silent
 *   LCD: "Water: WET/dry" and "Valve: CLOSED/open"; the same goes to serial.
 *   PC2 blinks = program alive.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "leak.h"
#include "buzzer.h"
#include "valve.h"

static volatile u16 msCounter  = 0;
static volatile u8  secondFlag = 0;

static void Tick_1ms(void)
{
    Buzzer_Tick1ms();
    Leak_Tick1ms();
    msCounter++;
    if (msCounter >= 1000)
    {
        msCounter  = 0;
        secondFlag = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
}

int main(void)
{
    u8 wet;
    u8 sw;
    u8 closed;
    u8 muted = 0;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN4, DIO_INPUT_PULLUP);   /* board switch */

    Buzzer_Init();
    Valve_Init();
    Leak_Init();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    TWI_Init();
    GIE_Enable();

    LCD_Init();
    UART_SendString("\r\nWater only test\r\n");

    for (;;)
    {
        wet = Leak_IsWet();
        DIO_GetPinValue(DIO_PORTB, DIO_PIN4, &sw);      /* 0 = pressed */
        DIO_SetPinValue(DIO_PORTC, DIO_PIN4, wet ? DIO_HIGH : DIO_LOW);

        if (wet)
        {
            Valve_Close(VALVE_WATER);
            if (sw == 0)
            {
                muted = 1;
            }
            Buzzer_SetMode(muted ? BUZZER_OFF : BUZZER_SLOW);
        }
        else
        {
            muted = 0;
            Buzzer_SetMode(BUZZER_OFF);
            if (sw == 0)
            {
                Valve_Open(VALVE_WATER);
            }
        }

        if (secondFlag)
        {
            secondFlag = 0;
            closed = Valve_IsClosed(VALVE_WATER);
            LCD_WriteLine(0, wet    ? "Water: WET"    : "Water: dry");
            LCD_WriteLine(1, closed ? "Valve: CLOSED" : "Valve: open");
            UART_SendString(wet    ? "WET  "    : "dry  ");
            UART_SendString(closed ? "CLOSED\r\n" : "open\r\n");
        }
    }
}
