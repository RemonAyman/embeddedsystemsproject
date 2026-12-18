/*
 * mq5.h — HAL driver for the MQ-5 gas sensor module (LPG / natural gas).
 *
 * Wiring: VCC -> 5V, GND -> GND, AO (analog out) -> PA0 (ADC0). DO is not used.
 * Inside there is a small heater + a sensing layer whose resistance drops when gas
 * is near, so the AO voltage RISES with more gas.
 *
 * The heater needs time: readings are high right after power-up and fall slowly.
 * MQ5_IsWarm() is 1 after MQ5_WARMUP_MS. (A brand-new sensor settles even better
 * after many hours of first use.)
 *
 * "Baseline": the clean-air reading is not the same every day (we saw 250 one day
 * and 365 another), so fixed limits do not work. The first reading after warm-up is
 * the baseline, and the limits are measured from it. The baseline may only move DOWN
 * (at most 1 step per second, the sensor keeps settling). It never moves up, so a
 * slow gas leak is not "learned" as clean air.
 * MQ5_BASE_MAX: if gas is already there at power-up, the baseline is capped, so
 * strong gas still gives an alarm.
 *
 * "Hysteresis": the alarm turns ON at baseline + MQ5_DELTA_ON but only turns OFF
 * again at baseline + MQ5_DELTA_OFF, so a reading near the limit does not flicker
 * the alarm on/off.
 *
 * Uses the HAL analog scanner (Analog_StartScan must run regularly).
 */
#ifndef MQ5_H
#define MQ5_H

#include "std_types.h"

#define MQ5_WARMUP_MS    60000UL   /* 60 s */
#define MQ5_DELTA_ON     150       /* gas detected at baseline + this */
#define MQ5_DELTA_OFF    60        /* gas cleared  at baseline + this */
#define MQ5_BASE_MAX     500       /* highest clean-air value we accept */
#define MQ5_BASE_MIN     100       /* lowest (a loose AO wire reads near 0) */

u16 MQ5_GetRaw(void);              /* 0..1023 (averaged) */
u8  MQ5_IsWarm(void);
u8  MQ5_GasDetected(void);         /* 1 = gas, with hysteresis; always 0 while warming */

u16 MQ5_GetBaseline(void);         /* clean-air value, 0 until the sensor is warm */

#endif /* MQ5_H */
