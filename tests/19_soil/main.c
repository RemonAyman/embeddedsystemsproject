/*
 * Test 19: soil moisture sensor: signal (AO) on PA2, supply (VCC) from PB3.
 *
 * The probe rusts quickly if current flows through wet soil all the time, so the
 * sensor gets power from PB3 only while we measure (the module needs a few mA,
 * a pin can give 20 mA). One measurement every second:
 *     0 ms  PB3 = 1 (sensor ON)
 *   200 ms  voltage is stable: 4 scans, 20 ms apart (Analog_Get = their average)
 *   300 ms  take the number, PB3 = 0 (sensor OFF until the next second)
 *
 * This test only shows the raw number (LCD + serial). The dry/wet limits and
 * the direction (wet = low or wet = high) are chosen from what it prints.
 * PC2 is ON while the sensor has power, so it flashes once per second.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "analog.h"

static volatile u16 msCounter = 0;
static volatile u8  scanFlag  = 0;
static volatile u8  readFlag  = 0;

static void Tick_1ms(void)
{
    switch (msCounter)
    {
        case 0:
            DIO_SetPinValue(DIO_PORTB, DIO_PIN3, DIO_HIGH);
            DIO_SetPinValue(DIO_PORTC, DIO_PIN2, DIO_HIGH);
            break;
        case 200:
        case 220:
        case 240:
        case 260:
            scanFlag = 1;
            break;
        case 300:
            readFlag = 1;
            DIO_SetPinValue(DIO_PORTB, DIO_PIN3, DIO_LOW);
            DIO_SetPinValue(DIO_PORTC, DIO_PIN2, DIO_LOW);
            break;
        default:
            break;
    }
    msCounter++;
    if (msCounter >= 1000)
    {
        msCounter = 0;
    }
}

/* Write 'value' right-aligned in 4 characters */
static void PutNumber(char *text, u16 value)
{
    u8 i = 4;
    while (i > 0)
    {
        i--;
        text[i] = (value > 0 || i == 3) ? (char)('0' + value % 10) : ' ';
        value /= 10;
    }
}

int main(void)
{
    char row[] = "Soil     ";

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinValue(DIO_PORTB, DIO_PIN3, DIO_LOW);
    DIO_SetPinDirection(DIO_PORTB, DIO_PIN3, DIO_OUTPUT);

    UART_Init();
    TWI_Init();
    Analog_Init();
    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "Soil test");
    LCD_WriteLine(1, "");
    UART_SendString("\r\nSoil test: AO on PA2, power from PB3\r\n");

    for (;;)
    {
        if (scanFlag)
        {
            scanFlag = 0;
            Analog_StartScan();
        }
        if (readFlag)
        {
            readFlag = 0;
            if (Analog_Ready())
            {
                PutNumber(&row[5], Analog_Get(ANALOG_SOIL));
                LCD_WriteLine(0, row);
                UART_SendString(row);
                UART_SendString("\r\n");
            }
        }
    }
}
