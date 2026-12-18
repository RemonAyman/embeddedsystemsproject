/*
 * exti.h — MCAL External Interrupts INT0, INT1, INT2 for the ATmega32.
 *
 * An external interrupt makes the CPU jump to an ISR the moment a pin changes,
 * so the program never has to keep checking (polling) the pin.
 *
 *   INT0 = PD2  (project: PIR motion sensor)
 *   INT1 = PD3  (project: water-leak probe)
 *   INT2 = PB2  (project: MODE button)
 * The pin itself must be an input (set it with DIO_SetPinDirection first).
 *
 * "Sense" = which change on the pin fires the interrupt:
 *   LOW LEVEL  : all the time while the pin is 0   (INT0/INT1 only)
 *   ANY CHANGE : 0->1 and 1->0                      (INT0/INT1 only)
 *   FALLING    : 1->0                               (all three)
 *   RISING     : 0->1                               (all three)
 *
 * Registers used:
 *   MCUCR : ISC01:ISC00 = INT0 sense, ISC11:ISC10 = INT1 sense
 *           (00 low level, 01 any change, 10 falling, 11 rising)
 *   MCUCSR: ISC2 = INT2 sense (0 falling, 1 rising)
 *   GICR  : INT0 / INT1 / INT2 bits = enable each interrupt
 *   GIFR  : INTF0 / INTF1 / INTF2 = "it happened" flags (writing 1 clears a flag)
 */
#ifndef EXTI_H
#define EXTI_H

#include "std_types.h"

/* Interrupt numbers */
#define EXTI_INT0   0
#define EXTI_INT1   1
#define EXTI_INT2   2

/* Sense options */
#define EXTI_LOW_LEVEL    0
#define EXTI_ANY_CHANGE   1
#define EXTI_FALLING      2
#define EXTI_RISING       3

/* Set the sense, clear any old flag and enable the interrupt. */
Std_Return EXTI_Init(u8 intNumber, u8 sense);

/* Change the sense later (e.g. wait for the PIR to go back LOW). */
Std_Return EXTI_SetSense(u8 intNumber, u8 sense);

Std_Return EXTI_Enable (u8 intNumber);
Std_Return EXTI_Disable(u8 intNumber);

/* Function the ISR calls when the interrupt fires. Keep it short. */
Std_Return EXTI_SetCallback(u8 intNumber, void (*callback)(void));

#endif /* EXTI_H */
