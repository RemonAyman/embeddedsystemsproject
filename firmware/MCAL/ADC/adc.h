/*
 * adc.h — MCAL Analog-to-Digital Converter for the ATmega32, interrupt-driven.
 *
 * The ADC turns a voltage on a PORTA pin (ADC0..ADC7 = PA0..PA7) into a number:
 *   result = Vin x 1024 / Vref      ->  0 V = 0,  5 V = 1023
 * With Vref = AVCC = 5 V, one step = 5 / 1024 = about 4.9 mV.
 * In the project: ADC0 (PA0) = MQ-5 gas, ADC1 (PA1) = LDR, ADC2 (PA2) = soil moisture.
 *
 * Registers used:
 *   ADMUX : REFS1:REFS0 = 0:1 -> reference = AVCC (5 V)
 *           ADLAR = 0          -> 10-bit result right-aligned in ADCH:ADCL
 *           MUX4:0             -> which channel to read (0..7 = PA0..PA7,
 *                                 30 = internal 1.22 V "bandgap", 31 = 0 V / GND)
 *   ADCSRA: ADEN  = 1 -> ADC on
 *           ADSC  = 1 -> start one conversion (goes back to 0 by itself when done)
 *           ADIE  = 1 -> interrupt when a conversion is finished (ADC_vect)
 *           ADIF      -> "finished" flag (cleared automatically when the ISR runs)
 *           ADPS2:0 = 111 -> ADC clock = 16 MHz / 128 = 125 kHz
 *                            (the ADC needs 50..200 kHz for full 10-bit accuracy)
 *   ADCL / ADCH: the result. ADCL must be read first, then ADCH.
 *
 * One conversion takes 13 ADC clocks = 13 / 125 kHz = 104 us.
 * The program starts a conversion and continues; when it is done the ISR hands the
 * result to the callback. Nothing waits.
 */
#ifndef ADC_H
#define ADC_H

#include "std_types.h"

#define ADC_CH_BANDGAP   30     /* internal 1.22 V reference: good self-test */
#define ADC_CH_GND       31     /* internal 0 V */

void       ADC_Init(void);

/* Start converting 'channel'. E_NOK = a conversion is still running or bad channel. */
Std_Return ADC_StartConversion(u8 channel);

/* 1 while a conversion is running. */
u8         ADC_IsBusy(void);

/* Function called (from the ISR) with each finished result 0..1023. Keep it short. */
void       ADC_SetCallback(void (*callback)(u16 result));

#endif /* ADC_H */
