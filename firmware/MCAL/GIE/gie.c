/*
 * gie.c — MCAL Global Interrupt Enable (bit I = bit 7 of SREG).
 */
#include <avr/io.h>
#include "std_types.h"
#include "bit_math.h"
#include "gie.h"

/* SREG_I (= 7, the I bit) is already defined in <avr/io.h>. */

void GIE_Enable(void)
{
    SET_BIT(SREG, SREG_I);
}

void GIE_Disable(void)
{
    CLR_BIT(SREG, SREG_I);
}

u8 GIE_SaveAndDisable(void)
{
    u8 state = SREG;              /* remember the whole status register (incl. I bit) */
    CLR_BIT(SREG, SREG_I);
    return state;
}

void GIE_Restore(u8 savedState)
{
    SREG = savedState;            /* I bit back to what it was */
}
