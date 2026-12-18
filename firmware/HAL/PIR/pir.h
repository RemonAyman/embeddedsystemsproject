/*
 * pir.h — HAL driver for the HC-SR505 mini PIR motion sensor (corridor).
 *
 * The sensor sees moving body heat. Its OUT pin goes HIGH (3.3 V) on motion and
 * stays HIGH about 8 s after the last movement, then goes back LOW by itself.
 *
 * Wiring: + -> 5V, OUT -> PD2 (INT0), - -> GND.
 * OUT is a clean signal made by a chip (not a contact), so no debounce is needed.
 *
 * No polling: INT0 fires on every change of PD2.
 * After power-up the sensor needs PIR_WARMUP_MS to learn the room; motion is
 * ignored until then.
 */
#ifndef PIR_H
#define PIR_H

#include "std_types.h"

#define PIR_WARMUP_MS   30000UL

void Pir_Init(void);
u8   Pir_IsReady(void);          /* 1 = warm-up finished */
u8   Pir_IsMotion(void);         /* 1 = OUT is HIGH now; always 0 while warming */
/* 1 = motion now, or it ended less than holdMs ago (for "light stays on 60 s") */
u8   Pir_IsActive(u32 holdMs);

#endif /* PIR_H */
