/*
 * Test 02: Timer0 1 ms tick + global interrupts. No _delay_ms anywhere.
 *   - PC2 toggles every 500 ms   -> one full blink per second.
 *   - PC4 turns ON 10 s after reset (press RESET and start a stopwatch to check).
 *   - PC3 stays off.
 * The main loop is EMPTY: everything happens in the Timer0 interrupt.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"

static volatile u16 blinkCounter = 0;

/* Called by the Timer0 ISR every 1 ms. Short on purpose. */
static void Tick_1ms(void)
{
    blinkCounter++;
    if (blinkCounter >= 500)
    {
        blinkCounter = 0;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }

    if (Timer0_GetMillis() == 10000UL)
    {
        DIO_SetPinValue(DIO_PORTC, DIO_PIN4, DIO_HIGH);
    }
}

int main(void)
{
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);
    DIO_SetPinValue(DIO_PORTC, DIO_PIN3, DIO_LOW);
    DIO_SetPinValue(DIO_PORTC, DIO_PIN4, DIO_LOW);

    Timer0_SetCallback(Tick_1ms);   /* 1) tell Timer0 what to call */
    Timer0_Init();                  /* 2) start the 1 ms tick      */
    GIE_Enable();                   /* 3) let interrupts run       */

    for (;;)
    {
        /* nothing: the CPU just waits for the next interrupt */
    }
}
