/*
 * Test 10: HAL RTC (DS3231) + LCD.
 *   LCD row 0: date and day, e.g. "03-12-26 Thu"   ("!" at the end = time not valid yet)
 *   LCD row 1: time and the DS3231 temperature, e.g. "22:15:30  24.5C"
 *
 * Set the clock by sending one line on the serial port (laptop or phone):
 *   T YYMMDD hhmmss W   without spaces, then Enter.   W = day of week, 1 = Mon .. 7 = Sun
 *   example: T2612032215304  = 2026-12-03 22:15:30, Thursday
 * The board answers "OK ..." or "ERR".
 * tools/set_rtc.ps1 sends the laptop's current time automatically.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "rtc.h"

#define LINE_MAX   20

static volatile u16 msCounter  = 0;
static volatile u8  secondFlag = 0;

static const char *dayNames[8] = { "???", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };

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

/* Two digits of 'value' into text[pos], text[pos+1] */
static void Put2(char *text, u8 pos, u8 value)
{
    text[pos]     = (char)('0' + (value / 10));
    text[pos + 1] = (char)('0' + (value % 10));
}

/* "12" -> 12, from two ASCII digits. 255 = not digits. */
static u8 Parse2(const char *text)
{
    if ((text[0] < '0') || (text[0] > '9') || (text[1] < '0') || (text[1] > '9'))
    {
        return 255;
    }
    return (u8)((text[0] - '0') * 10 + (text[1] - '0'));
}

/* Line "TYYMMDDhhmmssW" -> set the clock */
static void HandleLine(const char *line, u8 length)
{
    RTC_Time t;

    if ((length != 14) || (line[0] != 'T'))
    {
        UART_SendString("ERR use TYYMMDDhhmmssW\r\n");
        return;
    }
    t.year      = Parse2(&line[1]);
    t.month     = Parse2(&line[3]);
    t.date      = Parse2(&line[5]);
    t.hours     = Parse2(&line[7]);
    t.minutes   = Parse2(&line[9]);
    t.seconds   = Parse2(&line[11]);
    t.dayOfWeek = (u8)(line[13] - '0');

    if (RTC_SetTime(&t) == E_OK)          /* RTC_SetTime checks every range */
    {
        UART_SendString("OK time set\r\n");
    }
    else
    {
        UART_SendString("ERR bad value\r\n");
    }
}

static void ShowTime(void)
{
    RTC_Time t;
    s16  temperature;
    char row0[] = "dd-mm-yy ddd   ";
    char row1[] = "hh:mm:ss  --.-C";

    if (RTC_GetTime(&t) == E_NOK)
    {
        LCD_WriteLine(0, "RTC error");
        return;
    }

    Put2(row0, 0, t.date);
    Put2(row0, 3, t.month);
    Put2(row0, 6, t.year);
    row0[9]  = dayNames[(t.dayOfWeek <= 7) ? t.dayOfWeek : 0][0];
    row0[10] = dayNames[(t.dayOfWeek <= 7) ? t.dayOfWeek : 0][1];
    row0[11] = dayNames[(t.dayOfWeek <= 7) ? t.dayOfWeek : 0][2];
    row0[13] = RTC_TimeLost() ? '!' : ' ';

    Put2(row1, 0, t.hours);
    Put2(row1, 3, t.minutes);
    Put2(row1, 6, t.seconds);
    if ((RTC_GetTemperatureQuarter(&temperature) == E_OK) && (temperature >= 0))
    {
        Put2(row1, 10, (u8)(temperature / 4));                       /* whole degrees */
        row1[13] = (char)('0' + ((temperature % 4) * 25) / 10);     /* .0 .2 .5 .7 */
    }

    LCD_WriteLine(0, row0);
    LCD_WriteLine(1, row1);
}

int main(void)
{
    char line[LINE_MAX];
    u8   lineLength = 0;
    u8   received;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    TWI_Init();
    GIE_Enable();

    LCD_Init();
    if (RTC_Init() == E_NOK)
    {
        UART_SendString("\r\nDS3231 not found\r\n");
    }
    UART_SendString("\r\nRTC test. Set time: TYYMMDDhhmmssW\r\n");

    for (;;)
    {
        /* Collect received characters into a line; act on Enter */
        while (UART_ReadByte(&received) == E_OK)
        {
            if ((received == '\r') || (received == '\n'))
            {
                if (lineLength > 0)
                {
                    HandleLine(line, lineLength);
                    lineLength = 0;
                }
            }
            else if (lineLength < LINE_MAX)
            {
                line[lineLength] = (char)received;
                lineLength++;
            }
        }

        if (secondFlag)
        {
            secondFlag = 0;
            ShowTime();
        }
    }
}
