/*
 * uart.c — MCAL UART, 9600 8N1, interrupt-driven. Register details are in uart.h.
 *
 * "Ring buffer": an array used in a circle. 'head' = where the next byte is written,
 * 'tail' = where the next byte is read. head == tail -> empty.
 * When head reaches the end of the array it wraps back to 0.
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "std_types.h"
#include "bit_math.h"
#include "uart.h"

#define UART_UBRR_9600   103
#define UART_RX_SIZE     64          /* received bytes waiting to be read          */
#define UART_TX_SIZE     128         /* bytes waiting to be sent (max 255: u8 index) */

static volatile u8 rxBuf[UART_RX_SIZE];
static volatile u8 rxHead = 0;       /* written by the RXC ISR   */
static volatile u8 rxTail = 0;       /* read by UART_ReadByte    */

static volatile u8 txBuf[UART_TX_SIZE];
static volatile u8 txHead = 0;       /* written by UART_SendByte */
static volatile u8 txTail = 0;       /* read by the UDRE ISR     */

/* Move an index one step forward inside a buffer of 'size' bytes. */
static u8 NextIndex(u8 index, u8 size)
{
    index++;
    if (index >= size)
    {
        index = 0;                   /* wrap around */
    }
    return index;
}

void UART_Init(void)
{
    /* Baud rate 9600: UBRR = 103 (high byte 0, low byte 103) */
    UBRRH = 0;
    UBRRL = UART_UBRR_9600;

    /* Normal speed (U2X = 0) */
    CLR_BIT(UCSRA, U2X);

    /* Frame: 8 data bits, no parity, 1 stop bit.
       URSEL = 1 -> this write goes to UCSRC (not UBRRH). UCSZ1:UCSZ0 = 1:1 -> 8 bits. */
    UCSRC = (1 << URSEL) | (1 << UCSZ1) | (1 << UCSZ0);

    /* Turn on receiver + transmitter, and the "byte received" interrupt.
       UDRIE stays off until there is something to send. */
    UCSRB = (1 << RXEN) | (1 << TXEN) | (1 << RXCIE);
}

Std_Return UART_SendByte(u8 data)
{
    u8 next = NextIndex(txHead, UART_TX_SIZE);

    if (next == txTail)
    {
        return E_NOK;                /* buffer full: don't wait, just report it */
    }

    txBuf[txHead] = data;
    txHead = next;

    /* Enable "UDR empty" interrupt: the ISR below will send the byte. */
    SET_BIT(UCSRB, UDRIE);
    return E_OK;
}

Std_Return UART_SendString(const char *text)
{
    if (text == NULL)
    {
        return E_NOK;
    }
    while (*text != '\0')
    {
        if (UART_SendByte((u8)*text) == E_NOK)
        {
            return E_NOK;
        }
        text++;
    }
    return E_OK;
}

u8 UART_TxFree(void)
{
    u8 head = txHead;
    u8 tail = txTail;
    u8 used;

    if (head >= tail)
    {
        used = head - tail;
    }
    else
    {
        used = (UART_TX_SIZE - tail) + head;
    }
    return (UART_TX_SIZE - 1) - used;   /* one slot always stays empty (full != empty) */
}

u8 UART_Available(void)
{
    u8 head = rxHead;
    u8 tail = rxTail;

    if (head >= tail)
    {
        return head - tail;
    }
    return (UART_RX_SIZE - tail) + head;
}

Std_Return UART_ReadByte(u8 *data)
{
    if ((data == NULL) || (rxHead == rxTail))
    {
        return E_NOK;                /* nothing received */
    }
    *data = rxBuf[rxTail];
    rxTail = NextIndex(rxTail, UART_RX_SIZE);
    return E_OK;
}

/* A byte has arrived in UDR. Reading UDR also clears the RXC flag. */
ISR(USART_RXC_vect)
{
    u8 data = UDR;
    u8 next = NextIndex(rxHead, UART_RX_SIZE);

    if (next != rxTail)              /* if the buffer is full the byte is dropped */
    {
        rxBuf[rxHead] = data;
        rxHead = next;
    }
}

/* UDR is empty: send the next queued byte, or stop this interrupt if none is left. */
ISR(USART_UDRE_vect)
{
    if (txHead == txTail)
    {
        CLR_BIT(UCSRB, UDRIE);       /* nothing left to send */
    }
    else
    {
        UDR = txBuf[txTail];
        txTail = NextIndex(txTail, UART_TX_SIZE);
    }
}
