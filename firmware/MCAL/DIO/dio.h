/*
 * dio.h — MCAL Digital Input/Output driver for the ATmega32.
 *
 * Every port (A, B, C, D) has 8 pins and three 8-bit registers:
 *   DDRx  (Data Direction) : bit = 1 -> pin is OUTPUT, bit = 0 -> pin is INPUT
 *   PORTx (Port output)    : OUTPUT pin -> bit 1 = 5 V, bit 0 = 0 V
 *                            INPUT  pin -> bit 1 = internal pull-up ON, bit 0 = OFF
 *   PINx  (Port input)     : read-only, the real voltage level on each pin (1 = high)
 *
 * Upper layers (HAL / APP) call these functions and never touch DDR/PORT/PIN directly.
 */
#ifndef DIO_H
#define DIO_H

#include "std_types.h"

/* Port numbers */
#define DIO_PORTA   0
#define DIO_PORTB   1
#define DIO_PORTC   2
#define DIO_PORTD   3

/* Pin numbers inside a port */
#define DIO_PIN0    0
#define DIO_PIN1    1
#define DIO_PIN2    2
#define DIO_PIN3    3
#define DIO_PIN4    4
#define DIO_PIN5    5
#define DIO_PIN6    6
#define DIO_PIN7    7

/* Pin directions */
#define DIO_INPUT           0   /* input, floating (needs an external pull-up/down) */
#define DIO_INPUT_PULLUP    1   /* input with the chip's internal ~35 kOhm pull-up  */
#define DIO_OUTPUT          2

/* Pin levels */
#define DIO_LOW     0
#define DIO_HIGH    1

/* ---- one pin ---- */
Std_Return DIO_SetPinDirection(u8 port, u8 pin, u8 direction);
Std_Return DIO_SetPinValue    (u8 port, u8 pin, u8 value);
Std_Return DIO_TogglePin      (u8 port, u8 pin);
Std_Return DIO_GetPinValue    (u8 port, u8 pin, u8 *value);   /* writes 0 or 1 into *value */

/* ---- whole port (8 pins at once) ---- */
Std_Return DIO_SetPortDirection(u8 port, u8 directionMask);   /* bit 1 = output */
Std_Return DIO_SetPortValue    (u8 port, u8 value);
Std_Return DIO_GetPortValue    (u8 port, u8 *value);

#endif /* DIO_H */
