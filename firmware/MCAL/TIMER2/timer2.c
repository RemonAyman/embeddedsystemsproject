/*
 * timer2.c — MCAL Timer2, Fast PWM on OC2 (PD7), prescaler 64 (~976 Hz).
 * Register details are in timer2.h.
 */
#include <avr/io.h>
#include "std_types.h"
#include "bit_math.h"
#include "timer2.h"

void Timer2_InitPwm(void)
{
    TCCR2 = 0;                       /* stop and clear first */
    TCNT2 = 0;
    OCR2  = 0;

    /* Fast PWM: WGM21 = 1, WGM20 = 1 */
    SET_BIT(TCCR2, WGM21);
    SET_BIT(TCCR2, WGM20);

    /* Prescaler 64: CS22 = 1, CS21 = 0, CS20 = 0. This starts the timer.
       The pin stays disconnected (COM21:COM20 = 00) until a duty above 0 is set. */
    SET_BIT(TCCR2, CS22);

    CLR_BIT(PORTD, PD7);             /* when disconnected, PD7 is a plain LOW output */
}

void Timer2_SetDuty(u8 duty)
{
    if (duty == 0)
    {
        /* Disconnect the PWM: COM21:COM20 = 00 -> PD7 = PORTD bit 7 = LOW (fully off) */
        CLR_BIT(TCCR2, COM21);
        CLR_BIT(TCCR2, COM20);
    }
    else
    {
        OCR2 = duty;
        /* Non-inverting PWM: COM21 = 1, COM20 = 0 */
        SET_BIT(TCCR2, COM21);
        CLR_BIT(TCCR2, COM20);
    }
}
