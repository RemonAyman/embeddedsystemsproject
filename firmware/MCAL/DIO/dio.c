/*
 * dio.c — MCAL Digital Input/Output driver for the ATmega32.
 * Register meanings are explained at the top of dio.h.
 */
#include <avr/io.h>        /* register names: DDRA, PORTA, PINA, ... */
#include "std_types.h"
#include "bit_math.h"
#include "dio.h"

Std_Return DIO_SetPinDirection(u8 port, u8 pin, u8 direction)
{
    if (pin > DIO_PIN7)
    {
        return E_NOK;
    }

    if (direction == DIO_OUTPUT)
    {
        /* DDR bit = 1 -> output */
        switch (port)
        {
            case DIO_PORTA: SET_BIT(DDRA, pin); break;
            case DIO_PORTB: SET_BIT(DDRB, pin); break;
            case DIO_PORTC: SET_BIT(DDRC, pin); break;
            case DIO_PORTD: SET_BIT(DDRD, pin); break;
            default: return E_NOK;
        }
    }
    else if (direction == DIO_INPUT)
    {
        /* DDR bit = 0 -> input, PORT bit = 0 -> no pull-up (floating) */
        switch (port)
        {
            case DIO_PORTA: CLR_BIT(DDRA, pin); CLR_BIT(PORTA, pin); break;
            case DIO_PORTB: CLR_BIT(DDRB, pin); CLR_BIT(PORTB, pin); break;
            case DIO_PORTC: CLR_BIT(DDRC, pin); CLR_BIT(PORTC, pin); break;
            case DIO_PORTD: CLR_BIT(DDRD, pin); CLR_BIT(PORTD, pin); break;
            default: return E_NOK;
        }
    }
    else if (direction == DIO_INPUT_PULLUP)
    {
        /* DDR bit = 0 -> input, PORT bit = 1 -> internal pull-up ON,
           so an open (unpressed) pin reads 1 instead of floating */
        switch (port)
        {
            case DIO_PORTA: CLR_BIT(DDRA, pin); SET_BIT(PORTA, pin); break;
            case DIO_PORTB: CLR_BIT(DDRB, pin); SET_BIT(PORTB, pin); break;
            case DIO_PORTC: CLR_BIT(DDRC, pin); SET_BIT(PORTC, pin); break;
            case DIO_PORTD: CLR_BIT(DDRD, pin); SET_BIT(PORTD, pin); break;
            default: return E_NOK;
        }
    }
    else
    {
        return E_NOK;
    }
    return E_OK;
}

Std_Return DIO_SetPinValue(u8 port, u8 pin, u8 value)
{
    if (pin > DIO_PIN7)
    {
        return E_NOK;
    }

    if (value == DIO_HIGH)
    {
        switch (port)
        {
            case DIO_PORTA: SET_BIT(PORTA, pin); break;
            case DIO_PORTB: SET_BIT(PORTB, pin); break;
            case DIO_PORTC: SET_BIT(PORTC, pin); break;
            case DIO_PORTD: SET_BIT(PORTD, pin); break;
            default: return E_NOK;
        }
    }
    else if (value == DIO_LOW)
    {
        switch (port)
        {
            case DIO_PORTA: CLR_BIT(PORTA, pin); break;
            case DIO_PORTB: CLR_BIT(PORTB, pin); break;
            case DIO_PORTC: CLR_BIT(PORTC, pin); break;
            case DIO_PORTD: CLR_BIT(PORTD, pin); break;
            default: return E_NOK;
        }
    }
    else
    {
        return E_NOK;
    }
    return E_OK;
}

Std_Return DIO_TogglePin(u8 port, u8 pin)
{
    if (pin > DIO_PIN7)
    {
        return E_NOK;
    }

    switch (port)
    {
        case DIO_PORTA: TOG_BIT(PORTA, pin); break;
        case DIO_PORTB: TOG_BIT(PORTB, pin); break;
        case DIO_PORTC: TOG_BIT(PORTC, pin); break;
        case DIO_PORTD: TOG_BIT(PORTD, pin); break;
        default: return E_NOK;
    }
    return E_OK;
}

Std_Return DIO_GetPinValue(u8 port, u8 pin, u8 *value)
{
    if ((pin > DIO_PIN7) || (value == NULL))
    {
        return E_NOK;
    }

    /* Read PINx (the real level on the pin), not PORTx (what we wrote). */
    switch (port)
    {
        case DIO_PORTA: *value = GET_BIT(PINA, pin); break;
        case DIO_PORTB: *value = GET_BIT(PINB, pin); break;
        case DIO_PORTC: *value = GET_BIT(PINC, pin); break;
        case DIO_PORTD: *value = GET_BIT(PIND, pin); break;
        default: return E_NOK;
    }
    return E_OK;
}

Std_Return DIO_SetPortDirection(u8 port, u8 directionMask)
{
    switch (port)
    {
        case DIO_PORTA: DDRA = directionMask; break;
        case DIO_PORTB: DDRB = directionMask; break;
        case DIO_PORTC: DDRC = directionMask; break;
        case DIO_PORTD: DDRD = directionMask; break;
        default: return E_NOK;
    }
    return E_OK;
}

Std_Return DIO_SetPortValue(u8 port, u8 value)
{
    switch (port)
    {
        case DIO_PORTA: PORTA = value; break;
        case DIO_PORTB: PORTB = value; break;
        case DIO_PORTC: PORTC = value; break;
        case DIO_PORTD: PORTD = value; break;
        default: return E_NOK;
    }
    return E_OK;
}

Std_Return DIO_GetPortValue(u8 port, u8 *value)
{
    if (value == NULL)
    {
        return E_NOK;
    }

    switch (port)
    {
        case DIO_PORTA: *value = PINA; break;
        case DIO_PORTB: *value = PINB; break;
        case DIO_PORTC: *value = PINC; break;
        case DIO_PORTD: *value = PIND; break;
        default: return E_NOK;
    }
    return E_OK;
}
