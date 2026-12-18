/*
 * timer0.h — MCAL Timer0: the system "tick", one interrupt every 1 ms.
 *
 * Timer0 is an 8-bit counter (TCNT0) that counts clock pulses.
 * Mode CTC (Clear Timer on Compare match): TCNT0 counts 0, 1, ..., OCR0, then
 * goes back to 0 and raises the "compare match" interrupt (TIMER0_COMP_vect).
 *
 * The math at 16 MHz:
 *   prescaler 64      -> the timer counts at 16 000 000 / 64 = 250 000 counts per second
 *                        = one count every 4 us
 *   OCR0 = 249        -> 0..249 = 250 counts x 4 us = 1000 us = exactly 1 ms
 *
 * Registers used:
 *   TCCR0 (control): WGM01:WGM00 = 1:0 -> CTC mode
 *                    CS02:CS01:CS00 = 0:1:1 -> clock / 64 (writing 0:0:0 stops the timer)
 *   OCR0  (compare value) = 249
 *   TIMSK (interrupt mask): OCIE0 = 1 -> enable the compare-match interrupt
 *   TCNT0 (the counter itself)
 */
#ifndef TIMER0_H
#define TIMER0_H

#include "std_types.h"

/* Start Timer0 in CTC mode with a 1 ms interrupt. Global interrupts (GIE) must be
   enabled separately for the ISR to run. */
void Timer0_Init(void);

/* Stop the clock to Timer0 (no more ticks). */
void Timer0_Stop(void);

/* Give Timer0 the function to call every 1 ms (from inside the ISR).
   Keep that function very short: no delays, no LCD, no UART waiting. */
void Timer0_SetCallback(void (*callback)(void));

/* Milliseconds since Timer0_Init. Wraps around after ~49 days. */
u32 Timer0_GetMillis(void);

#endif /* TIMER0_H */
