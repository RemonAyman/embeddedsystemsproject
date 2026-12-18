/*
 * timer1.h — MCAL Timer1 as a 50 Hz PWM generator for the two servos.
 *
 * A hobby servo (SG90) wants one pulse every 20 ms (50 Hz). The pulse WIDTH sets
 * the angle: about 1.0 ms = one side, 1.5 ms = middle, 2.0 ms = other side
 * (many SG90s accept 0.5 .. 2.5 ms for the full 0..180 degrees).
 * The hardware makes these pulses by itself: no interrupt, no CPU time.
 *
 *   OC1A = PD5 -> gas-valve servo      OC1B = PD4 -> water-valve servo
 *   (set PD5 / PD4 as outputs with DIO first)
 *
 * The math at 16 MHz:
 *   prescaler 8   -> timer clock = 16 000 000 / 8 = 2 MHz -> one count = 0.5 us
 *   ICR1 = 39999  -> counts 0..39999 = 40 000 x 0.5 us = 20 ms = 50 Hz
 *   pulse of N us -> OCR1x = N x 2   (1500 us -> 3000)
 *
 * Registers used:
 *   TCCR1A / TCCR1B: WGM13:WGM10 = 1110 -> mode 14 "Fast PWM, TOP = ICR1"
 *                    COM1A1:COM1A0 = 10 -> OC1A pin HIGH at 0, LOW when TCNT1 = OCR1A
 *                    COM1B1:COM1B0 = 10 -> same for OC1B
 *                    CS12:CS10 = 010   -> clock / 8
 *   ICR1 : TOP value (period)       OCR1A / OCR1B : pulse width of each channel
 */
#ifndef TIMER1_H
#define TIMER1_H

#include "std_types.h"

#define TIMER1_CH_A   0     /* OC1A = PD5 */
#define TIMER1_CH_B   1     /* OC1B = PD4 */

/* Start Timer1 at 50 Hz. Both pins stay LOW until a channel is enabled. */
void       Timer1_InitServoPwm(void);

/* Pulse width in microseconds (0 .. 19999). */
Std_Return Timer1_SetPulseUs(u8 channel, u16 pulseUs);

/* Connect / disconnect the PWM to the pin. Disabled = pin LOW, servo relaxes. */
Std_Return Timer1_EnableChannel (u8 channel);
Std_Return Timer1_DisableChannel(u8 channel);

#endif /* TIMER1_H */
