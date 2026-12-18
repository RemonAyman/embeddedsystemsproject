/*
 * twi.h — MCAL TWI (= I2C) master for the ATmega32, 100 kHz.
 *
 * I2C = 2 wires shared by many chips: SCL (clock) = PC0, SDA (data) = PC1.
 * Every chip has a 7-bit address. On this project's bus:
 *   0x27 = LCD backpack (PCF8574)   0x50..0x53 = 24C08 EEPROM   0x68 = DS3231 clock
 *
 * One transfer:  START -> address + R/W bit -> data bytes -> STOP
 * After the address and after each byte written, the other chip answers ACK (= "got it").
 * No ACK after the address = no chip with that address.
 *
 * Speed: SCL = F_CPU / (16 + 2 x TWBR x prescaler) = 16 MHz / (16 + 2 x 72 x 1) = 100 kHz
 *
 * Registers used:
 *   TWBR : bit-rate value (72)
 *   TWSR : bits 7..3 = status code of the last step (e.g. 0x08 = START sent),
 *          bits 1..0 = prescaler (00 = 1)
 *   TWDR : the byte to send / the byte received
 *   TWCR : TWEN  = TWI on
 *          TWINT = "step finished" flag; writing 1 starts the next step
 *          TWSTA = send START, TWSTO = send STOP
 *          TWEA  = answer ACK after a received byte (0 = NACK, used on the last byte)
 *
 * Design choice: each step waits for TWINT, with a timeout so a stuck bus can never
 * freeze the program. One byte takes only ~90 us at 100 kHz, and the bus is used only
 * from the main loop (never from an ISR).
 */
#ifndef TWI_H
#define TWI_H

#include "std_types.h"

void       TWI_Init(void);

/* Low-level steps (used by the helpers below and by HAL drivers) */
Std_Return TWI_Start(void);                         /* START or repeated START */
void       TWI_Stop(void);
Std_Return TWI_SendAddress(u8 address7, u8 read);   /* read: 0 = write, 1 = read */
Std_Return TWI_WriteByte(u8 data);
Std_Return TWI_ReadByte(u8 *data, u8 sendAck);      /* sendAck = 0 on the last byte */

/* 1 if a chip answers at this address, 0 if not */
u8         TWI_Probe(u8 address7);

/* START, address+W, 'length' bytes, STOP */
Std_Return TWI_Write(u8 address7, const u8 *data, u8 length);

/* START, address+W, 'writeLength' bytes (e.g. a register number),
   repeated START, address+R, 'readLength' bytes, STOP */
Std_Return TWI_WriteRead(u8 address7, const u8 *writeData, u8 writeLength,
                         u8 *readData, u8 readLength);

#endif /* TWI_H */
