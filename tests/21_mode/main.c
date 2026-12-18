/*
 * Test 21: MODE button on PB2 (INT2) + status LEDs PC5 (PUMP) and PC6 (AWAY).
 * Wiring: button between PB2 and GND (internal pull-up -> pressed = LOW).
 *         PC5 -> 220 -> LED long leg, short leg -> GND.  Same for PC6.
 *
 *   each press of MODE -> switches HOME <-> AWAY: PC6 ON in AWAY, short chirp.
 *   PC5 blinks every second (stands for "pump running" later) = LED check.
 *   LCD row 0: "Mode: HOME/AWAY"   row 1: "presses N". Serial logs each press.
 *
 * Debounce: the interrupt (falling edge) only records the time. The main loop
 * accepts the press if the pin is still LOW 30 ms later and at least 300 ms
 * passed since the last accepted press. Contact bounce (5-20 edges) = one press.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "exti.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "buzzer.h"

#define DEBOUNCE_MS   30UL
#define LOCKOUT_MS    300UL

static volatile u16 msCounter = 0;
static volatile u8  edgeFlag  = 0;
static volatile u32 edgeMs    = 0;

static void Tick_1ms(void)
{
    Buzzer_Tick1ms();
    msCounter++;
    if (msCounter >= 1000)
    {
        msCounter = 0;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
        DIO_TogglePin(DIO_PORTC, DIO_PIN5);
    }
}

static void Mode_OnEdge(void)
{
    if (!edgeFlag)
    {
        edgeFlag = 1;
        edgeMs   = Timer0_GetMillis();
    }
}

int main(void)
{
    u8   away     = 0;
    u16  presses  = 0;
    u32  lastMs   = 0;
    u8   level;
    char row[]    = "presses      ";

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN5, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN6, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN2, DIO_INPUT_PULLUP);

    Buzzer_Init();
    UART_Init();
    TWI_Init();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    EXTI_SetCallback(EXTI_INT2, Mode_OnEdge);
    EXTI_Init(EXTI_INT2, EXTI_FALLING);
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "Mode: HOME");
    LCD_WriteLine(1, "press MODE");
    UART_SendString("\r\nMODE button test (PB2)\r\n");

    for (;;)
    {
        if (edgeFlag && ((Timer0_GetMillis() - edgeMs) >= DEBOUNCE_MS))
        {
            DIO_GetPinValue(DIO_PORTB, DIO_PIN2, &level);
            if ((level == 0) && ((Timer0_GetMillis() - lastMs) >= LOCKOUT_MS))
            {
                u16 n;
                u8  i;
                lastMs = Timer0_GetMillis();
                away   = !away;
                presses++;
                DIO_SetPinValue(DIO_PORTC, DIO_PIN6, away ? DIO_HIGH : DIO_LOW);
                Buzzer_SetMode(BUZZER_CHIRP);

                n = presses;
                for (i = 0; i < 5; i++)
                {
                    row[12 - i] = (n > 0 || i == 0) ? (char)('0' + n % 10) : ' ';
                    n /= 10;
                }
                LCD_WriteLine(0, away ? "Mode: AWAY" : "Mode: HOME");
                LCD_WriteLine(1, row);
                UART_SendString(away ? "press -> AWAY\r\n" : "press -> HOME\r\n");
            }
            edgeFlag = 0;
        }
    }
}
