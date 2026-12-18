/*
 * timer0.c — MCAL Timer0, 1 ms tick in CTC mode. The math is in timer0.h.
 */
#include <avr/io.h>
#include <avr/interrupt.h>   /* ISR() macro */
#include "std_types.h"
#include "bit_math.h"
#include "timer0.h"

#define TIMER0_OCR_1MS   249

/* Changed inside the ISR, so "volatile": tells the compiler to always read
   the real memory value and never keep a stale copy in a CPU register. */
static volatile u32 timer0Millis = 0;

/* The function the upper layer wants called every 1 ms (NULL = none). */
static void (*timer0Callback)(void) = NULL;

void Timer0_Init(void)
{
    TCCR0 = 0;                    /* stop the timer while we configure it */
    TCNT0 = 0;                    /* start counting from zero */
    OCR0  = TIMER0_OCR_1MS;       /* 250 counts = 1 ms */

    /* CTC mode: WGM01 = 1, WGM00 = 0 */
    SET_BIT(TCCR0, WGM01);
    CLR_BIT(TCCR0, WGM00);

    /* Enable the compare-match interrupt */
    SET_BIT(TIFR, OCF0);          /* clear any old flag (written 1 = clear) */
    SET_BIT(TIMSK, OCIE0);

    /* Prescaler 64: CS02 = 0, CS01 = 1, CS00 = 1. This line starts the timer. */
    CLR_BIT(TCCR0, CS02);
    SET_BIT(TCCR0, CS01);
    SET_BIT(TCCR0, CS00);
}

void Timer0_Stop(void)
{
    /* CS02:CS00 = 0:0:0 -> no clock -> timer stops */
    CLR_BIT(TCCR0, CS02);
    CLR_BIT(TCCR0, CS01);
    CLR_BIT(TCCR0, CS00);
}

void Timer0_SetCallback(void (*callback)(void))
{
    timer0Callback = callback;
}

u32 Timer0_GetMillis(void)
{
    u32 copy;
    u8  oldSreg = SREG;           /* remember whether interrupts were on */

    /* A u32 is 4 bytes; the CPU reads them one at a time. Block the ISR while
       copying so it cannot change the value halfway through the read. */
    CLR_BIT(SREG, SREG_I);        /* I bit = 0: interrupts off */
    copy = timer0Millis;
    SREG = oldSreg;               /* restore interrupts as they were */

    return copy;
}

/* Runs automatically every 1 ms when TCNT0 reaches OCR0. */
ISR(TIMER0_COMP_vect)
{
    timer0Millis++;
    if (timer0Callback != NULL)
    {
        timer0Callback();
    }
}
