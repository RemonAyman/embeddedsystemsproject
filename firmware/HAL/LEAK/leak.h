/*
 * leak.h — HAL driver for the 5C-05 water-leak probe (bathroom floor).
 *
 * The probe is just two copper tracks. Dry = open circuit. Water between the
 * tracks connects them (water conducts a little), like a weak switch.
 *
 * Wiring:
 *   probe wire 1 -> PD3 (INT1)
 *   probe wire 2 -> GND (- rail)
 *   1 MOhm resistor  PD3 -> 5V   (pull-up: keeps the pin HIGH while dry)
 *   100 nF capacitor PD3 -> GND  (filters noise on the long wire)
 * Dry -> PD3 HIGH.  Wet -> water pulls PD3 LOW.
 * A large 1 MOhm pull-up is needed because water is a poor conductor: the
 * internal pull-up (~40 kOhm) would be too strong and the pin would stay HIGH.
 *
 * No polling: INT1 fires on every change of PD3. A change only counts after the
 * pin has been quiet for LEAK_DEBOUNCE_MS (drops and splashes make many edges).
 * Leak_Tick1ms() must be called every 1 ms (from the app's Timer0 tick).
 */
#ifndef LEAK_H
#define LEAK_H

#include "std_types.h"

#define LEAK_DEBOUNCE_MS   300

void Leak_Init(void);
u8   Leak_IsWet(void);     /* 1 = water detected (debounced) */
void Leak_Tick1ms(void);   /* call every 1 ms */

#endif /* LEAK_H */
