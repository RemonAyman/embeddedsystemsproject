/*
 * Test 07: Timer2 PWM on PD7 -> an LED fades up and down.
 * Wiring: PD7 -> 220..330 Ohm -> LED long leg (+); LED short leg (-) -> GND.
 *
 * Every 10 ms (Timer0 tick) the duty moves one step: 0 -> 255 in about 2.5 s,
 * then back down to 0, and again. PC2 = ON while fading up, PC3 = ON while fading down.
 * The steps 64 / 128 / 255 are printed on the serial port.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "timer2.h"
#include "uart.h"

static volatile u8 stepFlag = 0;
static volatile u8 msCounter = 0;

static void Tick_1ms(void)
{
    msCounter++;
    if (msCounter >= 10)
    {
        msCounter = 0;
        stepFlag = 1;
    }
}

int main(void)
{
    u8 duty = 0;
    u8 goingUp = 1;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN7, DIO_OUTPUT);   /* OC2 */

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    Timer2_InitPwm();
    UART_Init();
    GIE_Enable();

    UART_SendString("\r\nPWM fade test on PD7\r\n");

    for (;;)
    {
        if (stepFlag)
        {
            stepFlag = 0;

            if (goingUp)
            {
                duty++;
                if (duty == 255) goingUp = 0;
            }
            else
            {
                duty--;
                if (duty == 0) goingUp = 1;
            }
            Timer2_SetDuty(duty);

            DIO_SetPinValue(DIO_PORTC, DIO_PIN2, goingUp ? DIO_HIGH : DIO_LOW);
            DIO_SetPinValue(DIO_PORTC, DIO_PIN3, goingUp ? DIO_LOW : DIO_HIGH);

            if (duty == 0)   UART_SendString("duty 0 (off)\r\n");
            if (duty == 128) UART_SendString("duty 128 (half)\r\n");
            if (duty == 255) UART_SendString("duty 255 (full)\r\n");
        }
    }
}
