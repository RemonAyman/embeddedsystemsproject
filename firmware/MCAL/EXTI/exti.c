/*
 * exti.c — MCAL External Interrupts INT0/INT1/INT2. Register details are in exti.h.
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "std_types.h"
#include "bit_math.h"
#include "exti.h"

/* One callback per interrupt: index 0 = INT0, 1 = INT1, 2 = INT2 */
static void (*extiCallback[3])(void) = { NULL, NULL, NULL };

Std_Return EXTI_SetSense(u8 intNumber, u8 sense)
{
    switch (intNumber)
    {
        case EXTI_INT0:
            if (sense > EXTI_RISING) return E_NOK;
            /* ISC01:ISC00 = the 2-bit sense value */
            if (sense & 0x02) SET_BIT(MCUCR, ISC01); else CLR_BIT(MCUCR, ISC01);
            if (sense & 0x01) SET_BIT(MCUCR, ISC00); else CLR_BIT(MCUCR, ISC00);
            SET_BIT(GIFR, INTF0);         /* changing the sense can set a false flag: clear it */
            break;

        case EXTI_INT1:
            if (sense > EXTI_RISING) return E_NOK;
            if (sense & 0x02) SET_BIT(MCUCR, ISC11); else CLR_BIT(MCUCR, ISC11);
            if (sense & 0x01) SET_BIT(MCUCR, ISC10); else CLR_BIT(MCUCR, ISC10);
            SET_BIT(GIFR, INTF1);
            break;

        case EXTI_INT2:
        {
            /* INT2 has only falling / rising. The datasheet says: disable INT2,
               change ISC2, clear the flag, then enable INT2 again. */
            u8 wasEnabled = GET_BIT(GICR, INT2);

            if ((sense != EXTI_FALLING) && (sense != EXTI_RISING)) return E_NOK;
            CLR_BIT(GICR, INT2);
            if (sense == EXTI_RISING) SET_BIT(MCUCSR, ISC2); else CLR_BIT(MCUCSR, ISC2);
            SET_BIT(GIFR, INTF2);
            if (wasEnabled) SET_BIT(GICR, INT2);
            break;
        }

        default:
            return E_NOK;
    }
    return E_OK;
}

Std_Return EXTI_Enable(u8 intNumber)
{
    switch (intNumber)
    {
        case EXTI_INT0: SET_BIT(GICR, INT0); break;
        case EXTI_INT1: SET_BIT(GICR, INT1); break;
        case EXTI_INT2: SET_BIT(GICR, INT2); break;
        default: return E_NOK;
    }
    return E_OK;
}

Std_Return EXTI_Disable(u8 intNumber)
{
    switch (intNumber)
    {
        case EXTI_INT0: CLR_BIT(GICR, INT0); break;
        case EXTI_INT1: CLR_BIT(GICR, INT1); break;
        case EXTI_INT2: CLR_BIT(GICR, INT2); break;
        default: return E_NOK;
    }
    return E_OK;
}

Std_Return EXTI_Init(u8 intNumber, u8 sense)
{
    if (EXTI_SetSense(intNumber, sense) == E_NOK)
    {
        return E_NOK;
    }
    return EXTI_Enable(intNumber);
}

Std_Return EXTI_SetCallback(u8 intNumber, void (*callback)(void))
{
    if (intNumber > EXTI_INT2)
    {
        return E_NOK;
    }
    extiCallback[intNumber] = callback;
    return E_OK;
}

/* The CPU clears the INTFx flag by itself when it enters each ISR. */
ISR(INT0_vect)
{
    if (extiCallback[EXTI_INT0] != NULL) extiCallback[EXTI_INT0]();
}

ISR(INT1_vect)
{
    if (extiCallback[EXTI_INT1] != NULL) extiCallback[EXTI_INT1]();
}

ISR(INT2_vect)
{
    if (extiCallback[EXTI_INT2] != NULL) extiCallback[EXTI_INT2]();
}
