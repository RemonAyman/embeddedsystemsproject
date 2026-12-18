/*
 * bit_math.h — change or read ONE bit of a register without touching the others.
 *   SET_BIT(PORTC, 2)  ->  PORTC |=  (1 << 2)   bit 2 becomes 1
 *   CLR_BIT(PORTC, 2)  ->  PORTC &= ~(1 << 2)   bit 2 becomes 0
 *   TOG_BIT(PORTC, 2)  ->  PORTC ^=  (1 << 2)   bit 2 flips
 *   GET_BIT(PINB, 4)   ->  (PINB >> 4) & 1      returns 0 or 1
 */
#ifndef BIT_MATH_H
#define BIT_MATH_H

#define SET_BIT(REG, BIT)   ((REG) |=  (1U << (BIT)))
#define CLR_BIT(REG, BIT)   ((REG) &= ~(1U << (BIT)))
#define TOG_BIT(REG, BIT)   ((REG) ^=  (1U << (BIT)))
#define GET_BIT(REG, BIT)   (((REG) >> (BIT)) & 1U)

#endif /* BIT_MATH_H */
