/*
 * valve.h — HAL driver for the two shut-off valves, each one an SG90 servo.
 *
 *   VALVE_GAS   -> servo signal on PD5 (OC1A)
 *   VALVE_WATER -> servo signal on PD4 (OC1B)
 *
 * Servo wires: brown = GND (-), red = 5V (+), orange = signal.
 *
 * The valve is "open" at one servo angle and "closed" at another. The two pulse
 * widths below are first guesses: tune them when the servo is mounted on the model.
 * The PWM stays on all the time, so the servo holds its position firmly.
 */
#ifndef VALVE_H
#define VALVE_H

#include "std_types.h"

#define VALVE_GAS     0
#define VALVE_WATER   1

#define VALVE_OPEN_US    1000   /* pulse width for "open"   (one side)   */
#define VALVE_CLOSED_US  2000   /* pulse width for "closed" (other side) */

void Valve_Init(void);             /* both valves start OPEN */
void Valve_Open(u8 valve);
void Valve_Close(u8 valve);
u8   Valve_IsClosed(u8 valve);     /* 1 = closed */

#endif /* VALVE_H */
