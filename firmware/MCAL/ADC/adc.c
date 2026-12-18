/*
 * adc.c — MCAL ADC, AVCC reference, prescaler 128, interrupt-driven.
 * Register details are in adc.h.
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "std_types.h"
#include "bit_math.h"
#include "adc.h"

static void (*adcCallback)(u16 result) = NULL;

void ADC_Init(void)
{
    /* Reference = AVCC: REFS1 = 0, REFS0 = 1. Result right-aligned: ADLAR = 0.
       Channel 0 for now (MUX4:0 = 00000). */
    ADMUX = (1 << REFS0);

    /* ADC on, conversion-complete interrupt on, prescaler 128 (ADPS2:0 = 111).
       Not started yet (ADSC = 0), no auto-trigger (ADATE = 0). */
    ADCSRA = (1 << ADEN) | (1 << ADIE) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

Std_Return ADC_StartConversion(u8 channel)
{
    /* Allowed: 0..7 (PA0..PA7), 30 (1.22 V bandgap), 31 (GND).
       8..29 are differential/gain modes that this project does not use. */
    if ((channel > 7) && (channel != ADC_CH_BANDGAP) && (channel != ADC_CH_GND))
    {
        return E_NOK;
    }
    if (GET_BIT(ADCSRA, ADSC))
    {
        return E_NOK;                 /* still busy with the previous conversion */
    }

    /* Keep REFS/ADLAR (top 3 bits), replace MUX4:0 (low 5 bits) with the channel */
    ADMUX = (ADMUX & 0xE0) | channel;

    SET_BIT(ADCSRA, ADSC);            /* start */
    return E_OK;
}

u8 ADC_IsBusy(void)
{
    return GET_BIT(ADCSRA, ADSC);
}

void ADC_SetCallback(void (*callback)(u16 result))
{
    adcCallback = callback;
}

/* Conversion finished. */
ISR(ADC_vect)
{
    u16 result = ADCL;                /* ADCL first ...              */
    result |= ((u16)ADCH << 8);       /* ... then ADCH (2 top bits)  */

    if (adcCallback != NULL)
    {
        adcCallback(result);
    }
}
