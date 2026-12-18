/*
 * rtc.h — HAL driver for the DS3231 real-time clock on the board (I2C address 0x68).
 *
 * The DS3231 keeps the date and time by itself (and keeps running on the CR2032
 * battery when the board is off). We only read it, or set it once.
 *
 * DS3231 registers used (all numbers are stored in BCD: 0x45 = "45"):
 *   0x00 seconds  0x01 minutes  0x02 hours (bit 6 = 0 -> 24-hour mode)
 *   0x03 day of week (1..7, we use 1 = Monday)  0x04 date  0x05 month  0x06 year (00..99)
 *   0x0E control: bit 7 EOSC = 0 -> oscillator keeps running on the battery
 *   0x0F status : bit 7 OSF  = 1 -> the clock stopped at some point (time not valid)
 *   0x11 / 0x12 : temperature, whole degrees / quarter degrees (bits 7..6)
 */
#ifndef RTC_H
#define RTC_H

#include "std_types.h"

typedef struct
{
    u8 seconds;     /* 0..59 */
    u8 minutes;     /* 0..59 */
    u8 hours;       /* 0..23 */
    u8 dayOfWeek;   /* 1 = Monday .. 7 = Sunday */
    u8 date;        /* 1..31 */
    u8 month;       /* 1..12 */
    u8 year;        /* 0..99 -> 2000..2099 */
} RTC_Time;

/* E_NOK = no DS3231 on the bus. TWI_Init must be called first. */
Std_Return RTC_Init(void);

Std_Return RTC_GetTime(RTC_Time *time);
Std_Return RTC_SetTime(const RTC_Time *time);   /* also clears the "stopped" flag */

/* 1 = the clock stopped since it was last set (e.g. battery missing) -> time not valid */
u8         RTC_TimeLost(void);

/* Chip temperature in quarter degrees C (e.g. 98 = 24.5 C). E_NOK on bus error. */
Std_Return RTC_GetTemperatureQuarter(s16 *quarterDegrees);

#endif /* RTC_H */
