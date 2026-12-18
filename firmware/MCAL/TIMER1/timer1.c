/*
 * timer1.c — MCAL Timer1, mode 14 Fast PWM, TOP = ICR1 = 39999, prescaler 8 -> 50 Hz.
 * Register details are in timer1.h.
 */
#include <avr/io.h>
#include "std_types.h"
#include "bit_math.h"
#include "timer1.h"

#define TIMER1_TOP_20MS   39999U
#define TIMER1_MAX_US     19999U     /* a pulse must be shorter than the 20 ms period */

void Timer1_InitServoPwm(void)
{
    TCCR1A = 0;                      /* stop and clear everything first */
    TCCR1B = 0;
    TCNT1  = 0;

    ICR1  = TIMER1_TOP_20MS;         /* period = 20 ms */
    OCR1A = 0;                       /* no pulse until someone sets one */
    OCR1B = 0;

    /* Mode 14: WGM13 = 1, WGM12 = 1 (in TCCR1B), WGM11 = 1, WGM10 = 0 (in TCCR1A) */
    SET_BIT(TCCR1A, WGM11);
    CLR_BIT(TCCR1A, WGM10);
    SET_BIT(TCCR1B, WGM12);
    SET_BIT(TCCR1B, WGM13);

    /* Prescaler 8: CS12 = 0, CS11 = 1, CS10 = 0. This starts the timer.
       The pins are not connected yet (COM bits = 0) -> enable channels later. */
    SET_BIT(TCCR1B, CS11);
}

Std_Return Timer1_SetPulseUs(u8 channel, u16 pulseUs)
{
    u16 counts;

    if (pulseUs > TIMER1_MAX_US)
    {
        return E_NOK;
    }
    counts = pulseUs * 2U;           /* one count = 0.5 us */

    switch (channel)
    {
        case TIMER1_CH_A: OCR1A = counts; break;
        case TIMER1_CH_B: OCR1B = counts; break;
        default: return E_NOK;
    }
    return E_OK;
}

Std_Return Timer1_EnableChannel(u8 channel)
{
    /* COM1x1:COM1x0 = 1:0 -> non-inverting PWM on the pin */
    switch (channel)
    {
        case TIMER1_CH_A: SET_BIT(TCCR1A, COM1A1); CLR_BIT(TCCR1A, COM1A0); break;
        case TIMER1_CH_B: SET_BIT(TCCR1A, COM1B1); CLR_BIT(TCCR1A, COM1B0); break;
        default: return E_NOK;
    }
    return E_OK;
}

Std_Return Timer1_DisableChannel(u8 channel)
{
    /* COM1x1:COM1x0 = 0:0 -> pin goes back to normal DIO (LOW if PORT bit is 0) */
    switch (channel)
    {
        case TIMER1_CH_A: CLR_BIT(TCCR1A, COM1A1); CLR_BIT(TCCR1A, COM1A0); break;
        case TIMER1_CH_B: CLR_BIT(TCCR1A, COM1B1); CLR_BIT(TCCR1A, COM1B0); break;
        default: return E_NOK;
    }
    return E_OK;
}
