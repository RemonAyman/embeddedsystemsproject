/*
 * Test 20: water pump through a MOSFET on PB1.
 * Press the board switch (SW, PB4) -> the pump runs PUMP_RUN_MS, then stops by itself.
 * It never starts alone, so it cannot run dry while you are still wiring.
 * Wiring: pump red -> +, pump black -> MOSFET middle leg (D), gate -> PB1 (+10k to GND),
 *         S -> GND, 1N4007 across the pump (stripe side to +).
 *
 * The switch is read every 10 ms in the timer tick; it counts as pressed after
 * 3 equal readings (30 ms), so contact bounce is ignored.
 * LCD shows ready / running. PC2 blinks = program alive. Serial logs start and stop.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"

#define PUMP_RUN_MS   3000UL

static volatile u16 msCounter = 0;
static volatile u8  pressFlag = 0;

static void Tick_1ms(void)
{
    static u8 lowCount = 0;
    u8 level;

    msCounter++;
    if ((msCounter % 10) == 0)
    {
        DIO_GetPinValue(DIO_PORTB, DIO_PIN4, &level);
        if (level)
        {
            lowCount = 0;                       /* released */
        }
        else if (lowCount < 3)
        {
            lowCount++;
            if (lowCount == 3) { pressFlag = 1; }   /* one event per press */
        }
    }
    if (msCounter >= 1000)
    {
        msCounter = 0;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
}

int main(void)
{
    u8  running = 0;
    u32 startMs = 0;

    DIO_SetPinValue(DIO_PORTB, DIO_PIN1, DIO_LOW);          /* pump OFF first */
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN1, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN4, DIO_INPUT);
    DIO_SetPinValue(DIO_PORTB, DIO_PIN4, DIO_HIGH);         /* pull-up for the switch */

    UART_Init();
    TWI_Init();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "Pump test");
    LCD_WriteLine(1, "Press SW");
    UART_SendString("\r\nPump test on PB1: press SW for 3 s\r\n");

    for (;;)
    {
        if (pressFlag)
        {
            pressFlag = 0;
            if (!running)
            {
                running = 1;
                startMs = Timer0_GetMillis();
                DIO_SetPinValue(DIO_PORTB, DIO_PIN1, DIO_HIGH);
                LCD_WriteLine(1, "Pump ON");
                UART_SendString("pump ON\r\n");
            }
        }
        if (running && ((Timer0_GetMillis() - startMs) >= PUMP_RUN_MS))
        {
            running = 0;
            DIO_SetPinValue(DIO_PORTB, DIO_PIN1, DIO_LOW);
            LCD_WriteLine(1, "Press SW");
            UART_SendString("pump off\r\n");
        }
    }
}
