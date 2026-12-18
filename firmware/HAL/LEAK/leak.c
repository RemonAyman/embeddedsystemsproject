/*
 * leak.c — water-leak probe on PD3 / INT1 with debounce. See leak.h.
 */
#include "leak.h"
#include "dio.h"
#include "exti.h"

static volatile u8  leakWet      = 0;   /* debounced state           */
static volatile u16 quietTimer   = 0;   /* ms left until we re-read   */

static u8 ReadWet(void)
{
    u8 value;
    DIO_GetPinValue(DIO_PORTD, DIO_PIN3, &value);
    return (value == DIO_LOW) ? 1 : 0;   /* LOW = water */
}

/* INT1 ISR: the pin changed, (re)start the quiet-time countdown */
static void Leak_OnEdge(void)
{
    quietTimer = LEAK_DEBOUNCE_MS;
}

void Leak_Init(void)
{
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN3, DIO_INPUT);   /* no internal pull-up */
    leakWet = ReadWet();

    EXTI_SetCallback(EXTI_INT1, Leak_OnEdge);
    EXTI_Init(EXTI_INT1, EXTI_ANY_CHANGE);
}

u8 Leak_IsWet(void)
{
    return leakWet;
}

void Leak_Tick1ms(void)
{
    if (quietTimer > 0)
    {
        quietTimer--;
        if (quietTimer == 0)
        {
            leakWet = ReadWet();   /* pin was quiet long enough: accept its level */
        }
    }
}
