/*
 * buzzer.h — HAL driver for the SFM-20B active buzzer.
 *
 * "Active" buzzer = it has its own oscillator inside: give it 5 V and it beeps,
 * no PWM/frequency needed. We only switch it ON/OFF.
 *
 * Wiring (through an NPN transistor, because the buzzer is a load):
 *   PB0 --[1 kOhm]--> BC547 base (B)
 *   BC547 emitter (E) -> GND
 *   BC547 collector (C) -> buzzer black wire (-)
 *   buzzer red wire (+) -> 5V
 * PB0 HIGH -> current flows into the base -> transistor conducts -> buzzer sounds.
 *
 * Beep patterns run without waiting: the APP calls Buzzer_Tick1ms() once every
 * millisecond (from its Timer0 tick), and the driver turns PB0 on/off by itself.
 */
#ifndef BUZZER_H
#define BUZZER_H

#include "std_types.h"

#define BUZZER_OFF        0   /* silent                                  */
#define BUZZER_CONTINUOUS 1   /* always on                               */
#define BUZZER_FAST       2   /* 150 ms on / 150 ms off  (gas alarm)     */
#define BUZZER_SLOW       3   /* 500 ms on / 500 ms off  (water / intruder) */
#define BUZZER_CHIRP      4   /* one 100 ms beep, then OFF (button feedback) */

void Buzzer_Init(void);
void Buzzer_SetMode(u8 mode);   /* one of the BUZZER_ modes above */
u8   Buzzer_GetMode(void);
void Buzzer_Tick1ms(void);      /* call every 1 ms */

#endif /* BUZZER_H */
