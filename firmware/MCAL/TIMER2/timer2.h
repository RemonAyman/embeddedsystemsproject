/*
 * timer2.h — MCAL Timer2 as a PWM output on OC2 = PD7 (garden lamps brightness).
 *
 * PWM = the pin switches ON/OFF very fast. The "duty cycle" = how much of each
 * period the pin is ON. The eye (and the LED) only sees the average:
 *   duty 0   -> always OFF       duty 128 -> ON half the time (about half brightness)
 *   duty 255 -> always ON
 *
 * The math at 16 MHz:
 *   Timer2 counts 0..255 (8 bits) = 256 counts per period
 *   prescaler 64 -> 16 000 000 / 64 / 256 = 976 Hz  (fast enough: no visible flicker)
 *
 * Registers used:
 *   TCCR2: WGM21:WGM20 = 1:1 -> Fast PWM mode (TOP = 255)
 *          COM21:COM20 = 1:0 -> non-inverting: pin HIGH at 0, LOW when TCNT2 = OCR2
 *          CS22:CS20 = 1:0:0 -> clock / 64
 *   OCR2 : duty value 0..255
 * Note: with OCR2 = 0 the hardware still gives a tiny 1-count pulse, so duty 0
 * disconnects the pin and holds it LOW to be truly OFF.
 * Set PD7 as an output with DIO first.
 */
#ifndef TIMER2_H
#define TIMER2_H

#include "std_types.h"

/* Start Timer2 in Fast PWM at ~976 Hz, output OFF (duty 0). */
void Timer2_InitPwm(void);

/* Brightness 0 (off) .. 255 (full). */
void Timer2_SetDuty(u8 duty);

#endif /* TIMER2_H */
