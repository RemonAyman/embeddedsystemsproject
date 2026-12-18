/*
 * rtc.c — HAL DS3231 driver over the MCAL TWI driver. Register map is in rtc.h.
 */
#include "std_types.h"
#include "bit_math.h"
#include "twi.h"
#include "rtc.h"

#define DS3231_ADDRESS      0x68
#define DS3231_REG_SECONDS  0x00
#define DS3231_REG_CONTROL  0x0E
#define DS3231_REG_STATUS   0x0F
#define DS3231_REG_TEMP_MSB 0x11

#define DS3231_EOSC_BIT     7       /* in CONTROL */
#define DS3231_OSF_BIT      7       /* in STATUS  */

/* BCD <-> normal number: 0x45 <-> 45 */
static u8 BcdToBin(u8 bcd) { return (u8)((bcd >> 4) * 10 + (bcd & 0x0F)); }
static u8 BinToBcd(u8 bin) { return (u8)(((bin / 10) << 4) | (bin % 10)); }

static Std_Return ReadRegs(u8 firstReg, u8 *data, u8 count)
{
    return TWI_WriteRead(DS3231_ADDRESS, &firstReg, 1, data, count);
}

static Std_Return WriteReg(u8 reg, u8 value)
{
    u8 frame[2];
    frame[0] = reg;                 /* which register */
    frame[1] = value;               /* new value */
    return TWI_Write(DS3231_ADDRESS, frame, 2);
}

Std_Return RTC_Init(void)
{
    u8 control;

    if (!TWI_Probe(DS3231_ADDRESS))
    {
        return E_NOK;
    }
    /* Make sure the oscillator runs on battery too: EOSC = 0 */
    if (ReadRegs(DS3231_REG_CONTROL, &control, 1) == E_NOK)
    {
        return E_NOK;
    }
    if (GET_BIT(control, DS3231_EOSC_BIT))
    {
        CLR_BIT(control, DS3231_EOSC_BIT);
        return WriteReg(DS3231_REG_CONTROL, control);
    }
    return E_OK;
}

Std_Return RTC_GetTime(RTC_Time *time)
{
    u8 regs[7];

    if (time == NULL)
    {
        return E_NOK;
    }
    /* Read the 7 time registers in one go so they all belong to the same second */
    if (ReadRegs(DS3231_REG_SECONDS, regs, 7) == E_NOK)
    {
        return E_NOK;
    }
    time->seconds   = BcdToBin(regs[0] & 0x7F);
    time->minutes   = BcdToBin(regs[1] & 0x7F);
    time->hours     = BcdToBin(regs[2] & 0x3F);    /* 24-hour mode */
    time->dayOfWeek = regs[3] & 0x07;
    time->date      = BcdToBin(regs[4] & 0x3F);
    time->month     = BcdToBin(regs[5] & 0x1F);    /* bit 7 = century, ignored */
    time->year      = BcdToBin(regs[6]);
    return E_OK;
}

Std_Return RTC_SetTime(const RTC_Time *time)
{
    u8 frame[8];
    u8 status;

    if ((time == NULL) || (time->seconds > 59) || (time->minutes > 59) ||
        (time->hours > 23) || (time->dayOfWeek < 1) || (time->dayOfWeek > 7) ||
        (time->date < 1) || (time->date > 31) || (time->month < 1) ||
        (time->month > 12) || (time->year > 99))
    {
        return E_NOK;
    }

    frame[0] = DS3231_REG_SECONDS;                 /* start at register 0 */
    frame[1] = BinToBcd(time->seconds);
    frame[2] = BinToBcd(time->minutes);
    frame[3] = BinToBcd(time->hours);              /* bit 6 = 0 -> 24-hour mode */
    frame[4] = time->dayOfWeek;
    frame[5] = BinToBcd(time->date);
    frame[6] = BinToBcd(time->month);
    frame[7] = BinToBcd(time->year);
    if (TWI_Write(DS3231_ADDRESS, frame, 8) == E_NOK)
    {
        return E_NOK;
    }

    /* Time is valid now: clear the "oscillator stopped" flag (OSF = 0) */
    if (ReadRegs(DS3231_REG_STATUS, &status, 1) == E_NOK)
    {
        return E_NOK;
    }
    CLR_BIT(status, DS3231_OSF_BIT);
    return WriteReg(DS3231_REG_STATUS, status);
}

u8 RTC_TimeLost(void)
{
    u8 status;

    if (ReadRegs(DS3231_REG_STATUS, &status, 1) == E_NOK)
    {
        return 1;                    /* can't tell -> treat as not valid */
    }
    return GET_BIT(status, DS3231_OSF_BIT);
}

Std_Return RTC_GetTemperatureQuarter(s16 *quarterDegrees)
{
    u8 regs[2];

    if ((quarterDegrees == NULL) || (ReadRegs(DS3231_REG_TEMP_MSB, regs, 2) == E_NOK))
    {
        return E_NOK;
    }
    /* regs[0] = whole degrees (signed), regs[1] bits 7..6 = quarters */
    *quarterDegrees = (s16)((s8)regs[0]) * 4 + (regs[1] >> 6);
    return E_OK;
}
