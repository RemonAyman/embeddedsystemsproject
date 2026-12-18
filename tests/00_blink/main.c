/*
 * Test 00: blink the first and last board LEDs (PC2, PC4) in turn; PC3 stays off.
 * Purpose: prove that compile -> USBasp burn -> 16 MHz crystal all work.
 * Each LED stays on 500 ms, so one full round = 1 s.
 * If the round takes ~16 s instead, the chip is running at 1 MHz, not 16 MHz.
 *
 * This is a throwaway test: it uses _delay_ms (busy waiting) on purpose.
 * The real project uses Timer0 interrupts instead.
 */
#define F_CPU 16000000UL      /* tell <util/delay.h> the clock speed */
#include <avr/io.h>
#include <util/delay.h>

int main(void)
{
    /* DDRC = Data Direction Register for port C.
       Bit = 1 -> pin is an OUTPUT. Make PC2, PC3, PC4 outputs. */
    DDRC |= (1 << PC2) | (1 << PC3) | (1 << PC4);

    /* PORTC = output value of port C. Bit = 1 -> pin gives 5 V (LED on),
       bit = 0 -> 0 V (LED off). The middle LED (PC3) stays off all the time. */
    PORTC &= ~(1 << PC3);

    for (;;)
    {
        PORTC |=  (1 << PC2);   /* first LED on  */
        PORTC &= ~(1 << PC4);   /* last LED off  */
        _delay_ms(500);

        PORTC &= ~(1 << PC2);   /* first LED off */
        PORTC |=  (1 << PC4);   /* last LED on   */
        _delay_ms(500);
    }
}
