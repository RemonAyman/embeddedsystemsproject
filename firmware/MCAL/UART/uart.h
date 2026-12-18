/*
 * uart.h — MCAL UART (serial port) for the ATmega32, fully interrupt-driven.
 *
 * Pins: PD0 = RXD (data in), PD1 = TXD (data out). Format: 9600 baud, 8 data bits,
 * no parity, 1 stop bit ("8N1") — the same as the CH340 USB chip and the HC-06.
 *
 * Baud rate (normal speed, U2X = 0):
 *   UBRR = F_CPU / (16 x baud) - 1 = 16 000 000 / (16 x 9600) - 1 = 103.17 -> 103  (error 0.2 %)
 *
 * Registers used:
 *   UDR    : data register. Write = send a byte, read = the byte that arrived.
 *   UBRRH/L: baud-rate divider (103).
 *   UCSRA  : status. RXC = a byte arrived, UDRE = UDR is empty, ready for the next byte.
 *   UCSRB  : RXEN / TXEN = turn receiver / transmitter on,
 *            RXCIE = interrupt when a byte arrives,
 *            UDRIE = interrupt when UDR is empty (used to send the next byte).
 *   UCSRC  : frame format (UCSZ1:0 = 11 -> 8 bits). Shares its address with UBRRH,
 *            so bit URSEL must be 1 when writing UCSRC.
 *
 * No function here ever waits. Bytes to send go into a 64-byte "TX buffer" and the
 * UDRE interrupt sends them one by one. Bytes that arrive are stored by the RXC
 * interrupt in a 64-byte "RX buffer" until the program reads them.
 */
#ifndef UART_H
#define UART_H

#include "std_types.h"

void       UART_Init(void);

/* Queue bytes for sending. E_NOK = the TX buffer is full (byte/rest of string dropped). */
Std_Return UART_SendByte(u8 data);
Std_Return UART_SendString(const char *text);

/* How many more bytes fit in the TX buffer right now (check before a long message). */
u8         UART_TxFree(void);

/* How many received bytes are waiting in the RX buffer. */
u8         UART_Available(void);

/* Take the oldest received byte. E_NOK = nothing received yet. */
Std_Return UART_ReadByte(u8 *data);

#endif /* UART_H */
