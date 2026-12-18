/*
 * mq5.c — HAL MQ-5 gas sensor. See mq5.h.
 */
#include "std_types.h"
#include "timer0.h"
#include "analog.h"
#include "mq5.h"

static u8 gasState = 0;            /* remembered alarm state for the hysteresis */
static u16 baseline = 0;           /* clean-air reading, 0 = not taken yet    */
static u32 lastDropMs = 0;         /* when the baseline last moved down       */

u16 MQ5_GetRaw(void)
{
    return Analog_Get(ANALOG_GAS);
}

u8 MQ5_IsWarm(void)
{
    return (Timer0_GetMillis() >= MQ5_WARMUP_MS);
}

u16 MQ5_GetBaseline(void)
{
    return baseline;
}

/* Take the baseline once after warm-up, then let it follow the reading down only */
static void UpdateBaseline(u16 raw)
{
    u32 now = Timer0_GetMillis();

    if (baseline == 0)
    {
        baseline = raw;
        if (baseline > MQ5_BASE_MAX)
        {
            baseline = MQ5_BASE_MAX;
        }
        if (baseline < MQ5_BASE_MIN)
        {
            baseline = MQ5_BASE_MIN;
        }
        lastDropMs = now;
    }
    else if ((raw < baseline) && (baseline > MQ5_BASE_MIN) && ((now - lastDropMs) >= 1000UL))
    {
        baseline--;
        lastDropMs = now;
    }
}

u8 MQ5_GasDetected(void)
{
    u16 raw;

    if (!MQ5_IsWarm() || !Analog_Ready())
    {
        gasState = 0;
        return 0;
    }

    raw = MQ5_GetRaw();
    UpdateBaseline(raw);
    if ((gasState == 0) && (raw >= baseline + MQ5_DELTA_ON))
    {
        gasState = 1;
    }
    else if ((gasState == 1) && (raw <= baseline + MQ5_DELTA_OFF))
    {
        gasState = 0;
    }
    return gasState;
}
