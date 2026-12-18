/*
 * Test 16: find a servo wiring fault. Both valve servos get the SAME commands:
 * close, wait 2 s, open, wait 2 s, for ever. No sensor is involved.
 *   gas servo   orange -> PD5      water servo orange -> PD4
 *   PC4 ON = both were told to CLOSE.   PC2 blinks = program alive.
 * One moves and the other does not -> wiring (or the servo) of the still one.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "valve.h"

static volatile u16 msCounter = 0;
static volatile u8  stepFlag  = 0;     /* every 2 s */

static void Tick_1ms(void)
{
    msCounter++;
    if ((msCounter % 500) == 0)
    {
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
    if (msCounter >= 2000)
    {
        msCounter = 0;
        stepFlag  = 1;
    }
}

int main(void)
{
    u8 closed = 0;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN0, DIO_OUTPUT);   /* buzzer stays silent */
    DIO_SetPinValue(DIO_PORTB, DIO_PIN0, DIO_LOW);

    Valve_Init();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    GIE_Enable();

    for (;;)
    {
        if (stepFlag)
        {
            stepFlag = 0;
            closed = !closed;
            if (closed)
            {
                Valve_Close(VALVE_GAS);
                Valve_Close(VALVE_WATER);
            }
            else
            {
                Valve_Open(VALVE_GAS);
                Valve_Open(VALVE_WATER);
            }
            DIO_SetPinValue(DIO_PORTC, DIO_PIN4, closed ? DIO_HIGH : DIO_LOW);
        }
    }
}
