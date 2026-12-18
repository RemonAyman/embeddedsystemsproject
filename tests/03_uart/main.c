/*
 * Test 03: UART at 9600 8N1 through the board's USB chip (CH340).
 *   - On start the board sends a welcome line.
 *   - Every 5 s it sends "alive N s".
 *   - Any character you type is sent back (echo), and PC3 toggles once per character.
 *   - PC2 blinks once per second (Timer0), to show the board is running.
 * Open a serial terminal on the board's COM port at 9600 baud to see it.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"

static volatile u16 msCounter = 0;
static volatile u8  secondFlag = 0;     /* set by the timer, cleared by main */

static void Tick_1ms(void)
{
    msCounter++;
    if (msCounter >= 1000)
    {
        msCounter = 0;
        secondFlag = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
}

/* Turn a number into text (e.g. 125 -> "125") and send it. */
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

    while (count > 0)                    /* digits were stored backwards */
    {
        count--;
        UART_SendByte((u8)digits[count]);
    }
}

int main(void)
{
    u8  received;
    u32 seconds = 0;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN4, DIO_OUTPUT);

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    GIE_Enable();

    UART_SendString("\r\nSmart Home - UART test (9600 8N1)\r\n");
    UART_SendString("Type anything: it comes back.\r\n");

    for (;;)
    {
        /* Bytes that the RX interrupt already stored: echo them back */
        while (UART_ReadByte(&received) == E_OK)
        {
            UART_SendByte(received);
            DIO_TogglePin(DIO_PORTC, DIO_PIN3);
        }

        /* Once per second (flag from the Timer0 interrupt) */
        if (secondFlag)
        {
            secondFlag = 0;
            seconds++;
            if ((seconds % 5) == 0)
            {
                UART_SendString("alive ");
                SendNumber(seconds);
                UART_SendString(" s\r\n");
            }
        }
    }
}
