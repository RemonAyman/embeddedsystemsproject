/*
 * pir.c — HC-SR505 on PD2 / INT0. See pir.h.
 */
#include "pir.h"
#include "dio.h"
#include "gie.h"
#include "exti.h"
#include "timer0.h"

static volatile u8  motionNow  = 0;   /* level of OUT                      */
static volatile u8  everMoved  = 0;   /* 1 = lastEndMs holds a real time   */
static volatile u32 lastEndMs  = 0;   /* when OUT last went back LOW       */

/* INT0 ISR: OUT changed, remember the new level (and the time it ended) */
static void Pir_OnEdge(void)
{
    u8 value;
    DIO_GetPinValue(DIO_PORTD, DIO_PIN2, &value);
    motionNow = (value == DIO_HIGH) ? 1 : 0;
    if ((motionNow == 0) && Pir_IsReady())
    {
        lastEndMs = Timer0_GetMillis();
        everMoved = 1;
    }
}

void Pir_Init(void)
{
    u8 value;
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN2, DIO_INPUT);
    DIO_GetPinValue(DIO_PORTD, DIO_PIN2, &value);
    motionNow = (value == DIO_HIGH) ? 1 : 0;

    EXTI_SetCallback(EXTI_INT0, Pir_OnEdge);
    EXTI_Init(EXTI_INT0, EXTI_ANY_CHANGE);
}

u8 Pir_IsReady(void)
{
    return (Timer0_GetMillis() >= PIR_WARMUP_MS);
}

u8 Pir_IsMotion(void)
{
    return (motionNow && Pir_IsReady());
}

u8 Pir_IsActive(u32 holdMs)
{
    u8  moved;
    u32 endMs;
    u8  sreg;

    if (Pir_IsMotion())
    {
        return 1;
    }
    /* a u32 is read in 4 steps: the ISR must not change it in the middle */
    sreg  = GIE_SaveAndDisable();
    moved = everMoved;
    endMs = lastEndMs;
    GIE_Restore(sreg);

    return (moved && ((Timer0_GetMillis() - endMs) < holdMs));
}
