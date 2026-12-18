/*
 * Test 09: HAL LCD over I2C.
 * Wiring: LCD backpack GND -> GND, VCC -> 5V, SDA -> PC1, SCL -> PC0.
 *   Row 0: "Smart Home"
 *   Row 1: the DS3231 time, updated every second ("RTC hh:mm:ss")
 * The serial port says whether the LCD was found and at which address.
 * If the backlight is on but no text shows, turn the small blue screw
 * (contrast potentiometer) on the back of the LCD.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"

#define DS3231_ADDRESS   0x68

static volatile u16 msCounter  = 0;
static volatile u8  secondFlag = 0;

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

/* Put two BCD digits (0x45 -> "45") into text[pos], text[pos+1] */
static void PutBcd(char *text, u8 pos, u8 bcd)
{
    text[pos]     = (char)('0' + (bcd >> 4));
    text[pos + 1] = (char)('0' + (bcd & 0x0F));
}

int main(void)
{
    const u8 firstRegister = 0x00;
    u8   timeRegs[3];
    char line[] = "RTC hh:mm:ss";
    u8   lcdOk;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    TWI_Init();
    GIE_Enable();

    lcdOk = (LCD_Init() == E_OK);
    if (lcdOk)
    {
        UART_SendString("\r\nLCD found at 0x");
        UART_SendByte((LCD_GetAddress() == 0x27) ? '2' : '3');
        UART_SendByte((LCD_GetAddress() == 0x27) ? '7' : 'F');
        UART_SendString("\r\n");
        LCD_WriteLine(0, "Smart Home");
    }
    else
    {
        UART_SendString("\r\nLCD NOT found (check SDA=PC1, SCL=PC0, 5V, GND)\r\n");
    }

    for (;;)
    {
        if (secondFlag && lcdOk)
        {
            secondFlag = 0;
            if (TWI_WriteRead(DS3231_ADDRESS, &firstRegister, 1, timeRegs, 3) == E_OK)
            {
                PutBcd(line, 4,  timeRegs[2] & 0x3F);
                PutBcd(line, 7,  timeRegs[1] & 0x7F);
                PutBcd(line, 10, timeRegs[0] & 0x7F);
                LCD_WriteLine(1, line);
            }
            else
            {
                LCD_WriteLine(1, "RTC error");
            }
        }
    }
}
