/*
 * Test 01: DIO driver.
 *   - PC2 blinks all the time  -> proves DIO_TogglePin + outputs work.
 *   - PC3 lights while the board switch on PB4 is pressed -> proves DIO_GetPinValue + pull-up.
 *   - PC4 stays off.
 *
 * We don't know yet whether the board switch pulls PB4 to GND (active LOW) or to 5 V
 * (active HIGH). We assume LOW. If PC3 is ON when the switch is NOT pressed,
 * change BUTTON_PRESSED_LEVEL to DIO_HIGH.
 *
 * Note: reading the switch in a loop is "polling". It is fine for this test only;
 * the real project reads buttons and sensors with interrupts.
 */
#include <util/delay.h>
#include "std_types.h"
#include "dio.h"

#define BUTTON_PRESSED_LEVEL   DIO_LOW

int main(void)
{
    u8 buttonLevel;
    u8 counter = 0;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN4, DIO_INPUT_PULLUP);   /* board switch */

    DIO_SetPinValue(DIO_PORTC, DIO_PIN4, DIO_LOW);

    for (;;)
    {
        /* Mirror the switch on PC3 */
        DIO_GetPinValue(DIO_PORTB, DIO_PIN4, &buttonLevel);
        if (buttonLevel == BUTTON_PRESSED_LEVEL)
        {
            DIO_SetPinValue(DIO_PORTC, DIO_PIN3, DIO_HIGH);
        }
        else
        {
            DIO_SetPinValue(DIO_PORTC, DIO_PIN3, DIO_LOW);
        }

        /* Toggle PC2 every 50 x 10 ms = 500 ms */
        _delay_ms(10);
        counter++;
        if (counter >= 50)
        {
            counter = 0;
            DIO_TogglePin(DIO_PORTC, DIO_PIN2);
        }
    }
}
