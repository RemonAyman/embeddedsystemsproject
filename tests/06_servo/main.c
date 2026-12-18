/*
 * Test 06: Timer1 50 Hz PWM -> SG90 servo on PD5 (OC1A). PD4 (OC1B) gets the same
 * pulses, so either pin works.
 * Every 2 seconds the pulse changes: 1000 us -> 1500 us -> 2000 us -> 1500 us -> ...
 * (roughly 45 -> 90 -> 135 -> 90 degrees; safe middle range, no end-stop buzzing).
 *   LEDs: PC2 = 1000 us, PC3 = 1500 us, PC4 = 2000 us
 * Each step is also printed on the laptop serial port (and the HC-06 if connected).
 *
 * SG90 wires: brown = GND, red = 5V, orange = signal (to PD5).
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "timer1.h"
#include "uart.h"

#define NUM_STEPS  4
static const u16 steps[NUM_STEPS] = { 1000, 1500, 2000, 1500 };

static volatile u16 msCounter = 0;
static volatile u8  stepFlag  = 0;

static void Tick_1ms(void)
{
    msCounter++;
    if (msCounter >= 2000)
    {
        msCounter = 0;
        stepFlag  = 1;
    }
}

static void SendNumber(u32 number)
{
    char digits[11];
    u8 count = 0;

    do
    {
        digits[count] = (char)('0' + (number % 10));
        number = number / 10;
        count++;
    } while (number > 0);

    while (count > 0)
    {
        count--;
        UART_SendByte((u8)digits[count]);
    }
}

static void ShowStep(u16 pulseUs)
{
    DIO_SetPinValue(DIO_PORTC, DIO_PIN2, (pulseUs == 1000) ? DIO_HIGH : DIO_LOW);
    DIO_SetPinValue(DIO_PORTC, DIO_PIN3, (pulseUs == 1500) ? DIO_HIGH : DIO_LOW);
    DIO_SetPinValue(DIO_PORTC, DIO_PIN4, (pulseUs == 2000) ? DIO_HIGH : DIO_LOW);

    UART_SendString("servo pulse ");
    SendNumber(pulseUs);
    UART_SendString(" us\r\n");
}

int main(void)
{
    u8 step = 1;                                   /* start in the middle (1500 us) */

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN5, DIO_OUTPUT);   /* OC1A */
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN4, DIO_OUTPUT);   /* OC1B */

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();

    Timer1_InitServoPwm();
    Timer1_SetPulseUs(TIMER1_CH_A, steps[step]);
    Timer1_SetPulseUs(TIMER1_CH_B, steps[step]);
    Timer1_EnableChannel(TIMER1_CH_A);
    Timer1_EnableChannel(TIMER1_CH_B);

    GIE_Enable();

    UART_SendString("\r\nServo test on PD5 / PD4\r\n");
    ShowStep(steps[step]);

    for (;;)
    {
        if (stepFlag)
        {
            stepFlag = 0;
            step++;
            if (step >= NUM_STEPS)
            {
                step = 0;
            }
            /* Only the compare value changes; the hardware keeps making pulses */
            Timer1_SetPulseUs(TIMER1_CH_A, steps[step]);
            Timer1_SetPulseUs(TIMER1_CH_B, steps[step]);
            ShowStep(steps[step]);
        }
    }
}
