/*
 * Test 08: TWI (I2C). No wiring needed: the DS3231 clock and the 24C08 EEPROM are
 * already on the board.
 *   1) Scan every address 0x08..0x77 and list the chips that answer.
 *      Expected: 0x50..0x53 (EEPROM 24C08), 0x68 (DS3231),
 *      and 0x27 once the LCD is plugged in.
 *   2) Every second read seconds/minutes/hours from the DS3231 and print them.
 *      The time may be wrong (never set) but the seconds must count up.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"

#define DS3231_ADDRESS   0x68
#define MAX_FOUND        16

static volatile u16 msCounter  = 0;
static volatile u8  secondFlag = 0;

static u8 foundList[MAX_FOUND];
static u8 foundCount = 0;
static u8 foundShown = 0;

static void Tick_1ms(void)
{
    msCounter++;
    if (msCounter >= 1000)
    {
        msCounter  = 0;
        secondFlag = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
}

static void SendHex(u8 value)
{
    const char hexDigits[] = "0123456789ABCDEF";
    UART_SendString("0x");
    UART_SendByte((u8)hexDigits[value >> 4]);
    UART_SendByte((u8)hexDigits[value & 0x0F]);
}

/* The DS3231 stores time in BCD: 0x45 means "45" (high nibble = tens). */
static void SendBcd(u8 bcd)
{
    UART_SendByte((u8)('0' + (bcd >> 4)));
    UART_SendByte((u8)('0' + (bcd & 0x0F)));
}

/* Ask every address; remember the ones that answer (printed later, a line at a time,
   so the 128-byte UART buffer never overflows). */
static void ScanBus(void)
{
    u8 address;

    for (address = 0x08; address <= 0x77; address++)
    {
        if (TWI_Probe(address) && (foundCount < MAX_FOUND))
        {
            foundList[foundCount] = address;
            foundCount++;
        }
    }
}

static void ShowFound(u8 address)
{
    UART_SendString("  found ");
    SendHex(address);
    if (address == 0x27)                        UART_SendString(" LCD (PCF8574)");
    if ((address >= 0x50) && (address <= 0x53)) UART_SendString(" EEPROM 24C08");
    if (address == 0x68)                        UART_SendString(" DS3231 clock");
    UART_SendString("\r\n");
}

int main(void)
{
    const u8 firstRegister = 0x00;        /* DS3231 register 0 = seconds */
    u8 timeRegs[3];                       /* seconds, minutes, hours */

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    TWI_Init();
    GIE_Enable();

    UART_SendString("\r\nI2C test (100 kHz)\r\nI2C scan:\r\n");
    ScanBus();
    if (foundCount == 0)
    {
        UART_SendString("  nothing found\r\n");
    }

    for (;;)
    {
        /* Print the scan results one line at a time, when there is room */
        if ((foundShown < foundCount) && (UART_TxFree() >= 40))
        {
            ShowFound(foundList[foundShown]);
            foundShown++;
        }

        /* Once all are shown: read the clock every second */
        if (secondFlag && (foundShown == foundCount))
        {
            secondFlag = 0;
            if (TWI_WriteRead(DS3231_ADDRESS, &firstRegister, 1, timeRegs, 3) == E_OK)
            {
                UART_SendString("DS3231 time ");
                SendBcd(timeRegs[2] & 0x3F);      /* hours (24 h mode bits) */
                UART_SendByte(':');
                SendBcd(timeRegs[1] & 0x7F);      /* minutes */
                UART_SendByte(':');
                SendBcd(timeRegs[0] & 0x7F);      /* seconds */
                UART_SendString("\r\n");
            }
            else
            {
                UART_SendString("DS3231 read failed\r\n");
            }
        }
    }
}
