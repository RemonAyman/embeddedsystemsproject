/*
 * std_types.h — short names for fixed-size integer types, used in every layer.
 * u8 = 8-bit unsigned (0..255): the size of every ATmega32 I/O register.
 */
#ifndef STD_TYPES_H
#define STD_TYPES_H

typedef unsigned char      u8;
typedef signed char        s8;
typedef unsigned int       u16;   /* int is 16 bits on AVR */
typedef signed int         s16;
typedef unsigned long      u32;
typedef signed long        s32;

/* Every driver function returns one of these, so the caller knows
   whether it was given a wrong port/pin number. */
typedef enum
{
    E_OK  = 0,
    E_NOK = 1
} Std_Return;

#ifndef NULL
#define NULL ((void *)0)
#endif

#endif /* STD_TYPES_H */
