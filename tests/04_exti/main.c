/*
 * Test 04: external interrupts, no sensors needed.
 *   PD2 (INT0), PD3 (INT1), PB2 (INT2) are inputs with the internal pull-up,
 *   so they read 1. Touch one of them to GND with a jumper wire -> 1->0 = FALLING
 *   edge -> its interrupt fires:
 *     INT0 -> PC2 toggles,  INT1 -> PC3 toggles,  INT2 -> PC4 toggles
 *   and a line "INTx count N" goes to the phone (HC-06) and the laptop (CH340).
 *
 * A wire touched by hand "bounces": the contact opens and closes several times in
 * a few milliseconds, so one touch may count 2, 3 or more. That is expected here;
 * the HAL layer will filter it (debounce) later.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "exti.h"
#include "uart.h"

static volatile u8  count0 = 0;      /* u8: read in one step, so main never sees half an update */
static volatile u8  count1 = 0;      /* u8: read in one step, so main never sees half an update */
static volatile u8  count2 = 0;      /* u8: read in one step, so main never sees half an update */

/* Callbacks: run inside the ISRs, so only count and toggle */
static void OnInt0(void) { count0++; DIO_TogglePin(DIO_PORTC, DIO_PIN2); }
static void OnInt1(void) { count1++; DIO_TogglePin(DIO_PORTC, DIO_PIN3); }
static void OnInt2(void) { count2++; DIO_TogglePin(DIO_PORTC, DIO_PIN4); }

static void SendNumber(u32 number)
{
    char digits[11];
    u8 count = 0;

    do
    {
        digits[count] = (char)('0' + (number % 10));
        number = number / 10;
        count++;
    } while (number > 0);

    while (count > 0)
    {
        count--;
        UART_SendByte((u8)digits[count]);
    }
}

static void Report(const char *name, u8 value)
{
    UART_SendString(name);
    UART_SendString(" count ");
    SendNumber(value);
    UART_SendString("\r\n");
}

int main(void)
{
    u8  shown0 = 0, shown1 = 0, shown2 = 0;
    u8  now;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);

    /* PA0 = output LOW (0 V): a "test GND" pin to touch the inputs with,
       because both real GND pins are in use. Safe: the inputs only have the
       ~35 kOhm internal pull-up, so very little current flows. */
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN0, DIO_OUTPUT);
    DIO_SetPinValue(DIO_PORTA, DIO_PIN0, DIO_LOW);

    DIO_SetPinDirection(DIO_PORTD, DIO_PIN2, DIO_INPUT_PULLUP);   /* INT0 */
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN3, DIO_INPUT_PULLUP);   /* INT1 */
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN2, DIO_INPUT_PULLUP);   /* INT2 */

    EXTI_SetCallback(EXTI_INT0, OnInt0);
    EXTI_SetCallback(EXTI_INT1, OnInt1);
    EXTI_SetCallback(EXTI_INT2, OnInt2);
    EXTI_Init(EXTI_INT0, EXTI_FALLING);
    EXTI_Init(EXTI_INT1, EXTI_FALLING);
    EXTI_Init(EXTI_INT2, EXTI_FALLING);

    UART_Init();
    GIE_Enable();

    UART_SendString("\r\nEXTI test: touch PD2, PD3 or PB2 to PA0 (or GND)\r\n");

    for (;;)
    {
        /* Report only when a counter changed (the ISR already did the work) */
        now = count0;
        if (now != shown0) { shown0 = now; Report("INT0 (PD2)", now); }
        now = count1;
        if (now != shown1) { shown1 = now; Report("INT1 (PD3)", now); }
        now = count2;
        if (now != shown2) { shown2 = now; Report("INT2 (PB2)", now); }
    }
}
