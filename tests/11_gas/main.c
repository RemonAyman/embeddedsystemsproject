/*
 * Test 11: MQ-5 gas sensor (HAL analog scanner + HAL MQ5) shown on the LCD.
 * Wiring: MQ-5 VCC -> 5V, GND -> GND, AO -> PA0. LCD stays on PC0/PC1.
 *
 *   LCD row 0: "Gas 123  max 140"     (raw 0..1023, highest value seen)
 *   LCD row 1: "warming 45s"  then  "OK"  or  "GAS DETECTED!"
 *   PC3 (GAS LED) ON while gas is detected. PC2 blinks = program alive.
 * Every second the same numbers go to the serial port, so the laptop can log them.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "analog.h"
#include "mq5.h"

static volatile u16 msCounter   = 0;
static volatile u8  scanFlag    = 0;    /* every 100 ms */
static volatile u8  secondFlag  = 0;    /* every 1 s    */

static void Tick_1ms(void)
{
    msCounter++;
    if ((msCounter % 100) == 0)
    {
        scanFlag = 1;
    }
    if (msCounter >= 1000)
    {
        msCounter  = 0;
        secondFlag = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
    }
}

/* Write 'value' right-aligned in 'width' characters at text[pos] */
static void PutNumber(char *text, u8 pos, u8 width, u16 value)
{
    u8 i = width;
    while (i > 0)
    {
        i--;
        text[pos + i] = (value > 0 || i == width - 1) ? (char)('0' + value % 10) : ' ';
        value /= 10;
    }
}

static void SendNumber(u16 number)
{
    char digits[6] = "     ";
    PutNumber(digits, 0, 5, number);
    UART_SendString(digits);
}

int main(void)
{
    u16  raw;
    u16  maxSeen = 0;
    char row0[] = "Gas     max     ";
    char row1[] = "warming   s     ";
    u32  secondsLeft;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTC, DIO_PIN3, DIO_OUTPUT);

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    TWI_Init();
    Analog_Init();
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "MQ-5 gas test");
    UART_SendString("\r\nMQ-5 test: raw value every second\r\n");

    for (;;)
    {
        if (scanFlag)
        {
            scanFlag = 0;
            Analog_StartScan();
        }

        if (secondFlag && Analog_Ready())
        {
            secondFlag = 0;

            raw = MQ5_GetRaw();
            if (MQ5_IsWarm() && (raw > maxSeen))
            {
                maxSeen = raw;                   /* track the peak only after warm-up */
            }

            PutNumber(row0, 4, 4, raw);
            PutNumber(row0, 12, 4, maxSeen);
            LCD_WriteLine(0, row0);

            if (!MQ5_IsWarm())
            {
                secondsLeft = (MQ5_WARMUP_MS - Timer0_GetMillis()) / 1000UL + 1;
                PutNumber(row1, 8, 2, (u16)secondsLeft);
                LCD_WriteLine(1, row1);
            }
            else if (MQ5_GasDetected())
            {
                LCD_WriteLine(1, "GAS DETECTED!");
            }
            else
            {
                LCD_WriteLine(1, "OK");
            }

            DIO_SetPinValue(DIO_PORTC, DIO_PIN3, MQ5_GasDetected() ? DIO_HIGH : DIO_LOW);

            UART_SendString("gas ");
            SendNumber(raw);
            UART_SendString("  base ");
            SendNumber(MQ5_GetBaseline());
            UART_SendString(MQ5_GasDetected() ? "  GAS" : "");
            UART_SendString(MQ5_IsWarm() ? "\r\n" : "  (warming)\r\n");
        }
    }
}
