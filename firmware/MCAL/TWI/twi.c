/*
 * twi.c — MCAL TWI (I2C) master, 100 kHz. Register details are in twi.h.
 */
#include <avr/io.h>
#include "std_types.h"
#include "bit_math.h"
#include "twi.h"

#define TWI_TWBR_100K      72
#define TWI_TIMEOUT        3000U     /* loop turns (~1 ms) before giving up */

/* Status codes (TWSR & 0xF8) from the datasheet */
#define TWI_START          0x08
#define TWI_REP_START      0x10
#define TWI_SLA_W_ACK      0x18
#define TWI_DATA_W_ACK     0x28
#define TWI_SLA_R_ACK      0x40
#define TWI_DATA_R_ACK     0x50
#define TWI_DATA_R_NACK    0x58

/* Status code of the last step (top 5 bits of TWSR) */
static u8 TWI_Status(void)
{
    return TWSR & 0xF8;
}

/* Wait until the hardware sets TWINT = "step finished". E_NOK on timeout. */
static Std_Return TWI_WaitStep(void)
{
    u16 count = 0;

    while (GET_BIT(TWCR, TWINT) == 0)
    {
        count++;
        if (count >= TWI_TIMEOUT)
        {
            return E_NOK;
        }
    }
    return E_OK;
}

void TWI_Init(void)
{
    TWBR = TWI_TWBR_100K;            /* 100 kHz with prescaler 1 */
    TWSR = 0;                        /* TWPS1:TWPS0 = 00 -> prescaler 1 */
    TWCR = (1 << TWEN);              /* TWI on (takes over PC0 / PC1) */
}

Std_Return TWI_Start(void)
{
    /* TWINT = 1 (clear flag, go), TWSTA = 1 (START), TWEN = 1 */
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    if (TWI_WaitStep() == E_NOK)
    {
        return E_NOK;
    }
    if ((TWI_Status() != TWI_START) && (TWI_Status() != TWI_REP_START))
    {
        return E_NOK;
    }
    return E_OK;
}

void TWI_Stop(void)
{
    u16 count = 0;

    /* TWINT = 1, TWSTO = 1 (STOP). The hardware clears TWSTO when the STOP is out. */
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
    while (GET_BIT(TWCR, TWSTO) && (count < TWI_TIMEOUT))
    {
        count++;
    }
}

Std_Return TWI_SendAddress(u8 address7, u8 read)
{
    /* Byte on the wire = 7-bit address shifted left + R/W bit (1 = read) */
    TWDR = (u8)((address7 << 1) | (read ? 1 : 0));
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (TWI_WaitStep() == E_NOK)
    {
        return E_NOK;
    }
    if (read)
    {
        return (TWI_Status() == TWI_SLA_R_ACK) ? E_OK : E_NOK;
    }
    return (TWI_Status() == TWI_SLA_W_ACK) ? E_OK : E_NOK;
}

Std_Return TWI_WriteByte(u8 data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (TWI_WaitStep() == E_NOK)
    {
        return E_NOK;
    }
    return (TWI_Status() == TWI_DATA_W_ACK) ? E_OK : E_NOK;
}

Std_Return TWI_ReadByte(u8 *data, u8 sendAck)
{
    if (data == NULL)
    {
        return E_NOK;
    }
    /* TWEA = 1 -> we answer ACK ("send more"), TWEA = 0 -> NACK ("that was the last") */
    if (sendAck)
    {
        TWCR = (1 << TWINT) | (1 << TWEA) | (1 << TWEN);
    }
    else
    {
        TWCR = (1 << TWINT) | (1 << TWEN);
    }
    if (TWI_WaitStep() == E_NOK)
    {
        return E_NOK;
    }
    if ((TWI_Status() != TWI_DATA_R_ACK) && (TWI_Status() != TWI_DATA_R_NACK))
    {
        return E_NOK;
    }
    *data = TWDR;
    return E_OK;
}

u8 TWI_Probe(u8 address7)
{
    u8 found = 0;

    if (TWI_Start() == E_OK)
    {
        if (TWI_SendAddress(address7, 0) == E_OK)
        {
            found = 1;
        }
    }
    TWI_Stop();
    return found;
}

Std_Return TWI_Write(u8 address7, const u8 *data, u8 length)
{
    Std_Return result = E_OK;
    u8 i;

    if ((data == NULL) && (length > 0))
    {
        return E_NOK;
    }
    if ((TWI_Start() == E_NOK) || (TWI_SendAddress(address7, 0) == E_NOK))
    {
        result = E_NOK;
    }
    for (i = 0; (i < length) && (result == E_OK); i++)
    {
        result = TWI_WriteByte(data[i]);
    }
    TWI_Stop();
    return result;
}

Std_Return TWI_WriteRead(u8 address7, const u8 *writeData, u8 writeLength,
                         u8 *readData, u8 readLength)
{
    Std_Return result = E_OK;
    u8 i;

    if ((readData == NULL) || (readLength == 0))
    {
        return E_NOK;
    }

    /* Part 1: write (e.g. which register to start reading from) */
    if ((TWI_Start() == E_NOK) || (TWI_SendAddress(address7, 0) == E_NOK))
    {
        result = E_NOK;
    }
    for (i = 0; (i < writeLength) && (result == E_OK); i++)
    {
        result = TWI_WriteByte(writeData[i]);
    }

    /* Part 2: repeated START, then read; ACK every byte except the last */
    if (result == E_OK)
    {
        if ((TWI_Start() == E_NOK) || (TWI_SendAddress(address7, 1) == E_NOK))
        {
            result = E_NOK;
        }
    }
    for (i = 0; (i < readLength) && (result == E_OK); i++)
    {
        result = TWI_ReadByte(&readData[i], (u8)(i < (readLength - 1)));
    }

    TWI_Stop();
    return result;
}
