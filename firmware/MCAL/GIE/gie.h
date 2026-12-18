/*
 * gie.h — MCAL Global Interrupt Enable.
 *
 * SREG (Status Register), bit 7 = I (Global Interrupt Enable):
 *   I = 1 -> the CPU accepts interrupts (each one must ALSO be enabled in its own peripheral)
 *   I = 0 -> every interrupt waits, no ISR runs
 * The CPU clears I automatically when it enters an ISR and sets it again on return.
 */
#ifndef GIE_H
#define GIE_H

#include "std_types.h"

void GIE_Enable(void);    /* I = 1 */
void GIE_Disable(void);   /* I = 0 */

/* For short "protected" sections (e.g. copying a 2-byte value that an ISR changes):
     u8 state = GIE_SaveAndDisable();  ...copy...  GIE_Restore(state);
   Restore puts the I bit back exactly as it was (on or off). */
u8   GIE_SaveAndDisable(void);
void GIE_Restore(u8 savedState);

#endif /* GIE_H */
