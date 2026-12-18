/*
 * Test 12: HAL buzzer (SFM-20B via BC547 on PB0).
 * Wiring: PB0 -> 1k -> BC547 base, emitter -> GND, collector -> buzzer (-), buzzer (+) -> 5V.
 *
 * Repeats every 12 s, the on-board LEDs show which step is playing:
 *   0-1 s   one CHIRP (short beep)          LEDs off
 *   2-3 s   CONTINUOUS                      PC3 on
 *   4-7 s   FAST beeps (gas alarm)          PC4 on
 *   8-11 s  SLOW beeps (water / intruder)   PC3 + PC4 on
 * PC2 blinks every second = program alive.
 * Holding the board switch (PB4) silences the buzzer.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "buzzer.h"

static volatile u16 msCounter  = 0;
static volatile u8  secondFlag = 0;

static void Tick_1ms(void)
{
    Buzzer_Tick1ms();
    msCounter++;
    if (msCounter >= 1000)
    {
        msCounter  = 0;
        secondFlag = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
}

int main(void)
{
    u8 second = 0;
    u8 wanted = BUZZER_OFF;
    u8 sw;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN4, DIO_INPUT_PULLUP);   /* board switch */

    Buzzer_Init();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    GIE_Enable();

    for (;;)
    {
        if (secondFlag)
        {
            secondFlag = 0;

            switch (second)
            {
                case 0:
                    wanted = BUZZER_OFF;
                    Buzzer_SetMode(BUZZER_CHIRP);    /* chirp turns itself off after 100 ms */
                    break;
                case 2:  wanted = BUZZER_CONTINUOUS; break;
                case 4:  wanted = BUZZER_FAST;       break;
                case 8:  wanted = BUZZER_SLOW;       break;
                default: break;
            }

            DIO_SetPinValue(DIO_PORTC, DIO_PIN3, (second >= 2 && second < 4) || second >= 8);
            DIO_SetPinValue(DIO_PORTC, DIO_PIN4, second >= 4);

            second++;
            if (second >= 12)
            {
                second = 0;
            }
        }

        DIO_GetPinValue(DIO_PORTB, DIO_PIN4, &sw);
        if (sw == 0)                                 /* switch pressed (active LOW) */
        {
            Buzzer_SetMode(BUZZER_OFF);
        }
        else if (wanted != BUZZER_OFF)
        {
            Buzzer_SetMode(wanted);                  /* same mode again = no restart */
        }
    }
}
