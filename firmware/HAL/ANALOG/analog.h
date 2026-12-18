/*
 * analog.h — HAL analog scanner: keeps the latest reading of the 3 analog sensors.
 *
 *   ANALOG_GAS   = ADC0 = PA0  (MQ-5)
 *   ANALOG_LIGHT = ADC1 = PA1  (LDR divider)
 *   ANALOG_SOIL  = ADC2 = PA2  (soil moisture)
 *
 * Call Analog_StartScan() regularly (e.g. every 100 ms from the timer flag).
 * The ADC then reads the three channels one after another by itself: each
 * "conversion finished" interrupt stores the value and starts the next channel.
 * Analog_Get() always returns the newest stored value; it never waits.
 *
 * Each stored value is the average of the last 4 readings (smoother numbers).
 */
#ifndef ANALOG_H
#define ANALOG_H

#include "std_types.h"

#define ANALOG_GAS     0
#define ANALOG_LIGHT   1
#define ANALOG_SOIL    2
#define ANALOG_COUNT   3

void Analog_Init(void);           /* sets PA0..PA2 as inputs and starts the ADC */
void Analog_StartScan(void);      /* ignored if the previous scan is still running */
u16  Analog_Get(u8 sensor);       /* 0..1023, averaged */
u8   Analog_Ready(void);          /* 1 after the first 4 full scans */

#endif /* ANALOG_H */
