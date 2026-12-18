/*
 * Test 18: light sensor (LDR) on PA1 -> garden lamps on PD7.
 * Wiring: + -> LDR -> PA1, and PA1 -> 10k -> GND (a voltage divider).
 *   bright -> LDR resistance is small -> PA1 near 5 V -> high number
 *   dark   -> LDR resistance is large -> PA1 near 0 V -> low number
 *
 *   number < DARK_LIMIT   -> night: lamps fade up to full
 *   number > BRIGHT_LIMIT -> day  : lamps fade down to off
 *   in between            -> keep the last decision, so the lamps do not flicker
 *                            around one limit (hysteresis)
 *   LCD row 0: "Light 1023"   row 1: "Day" / "Night: lamps ON"
 *   PC2 blinks every second = program alive. Serial: one line every second.
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "timer2.h"
#include "uart.h"
#include "twi.h"
#include "lcd.h"
#include "analog.h"

#define DARK_LIMIT     120      /* measured in the model: room light ~285, covered ~35 */
#define BRIGHT_LIMIT   180

static volatile u16 msCounter  = 0;
static volatile u8  fadeFlag   = 0;    /* every 4 ms   */
static volatile u8  scanFlag   = 0;    /* every 50 ms  */
static volatile u8  showFlag   = 0;    /* every 250 ms */
static volatile u8  secondFlag = 0;    /* every 1 s    */

static void Tick_1ms(void)
{
    msCounter++;
    if ((msCounter % 4) == 0)   { fadeFlag = 1; }
    if ((msCounter % 50) == 0)  { scanFlag = 1; }
    if ((msCounter % 250) == 0) { showFlag = 1; }
    if (msCounter >= 1000)
    {
        msCounter  = 0;
        secondFlag = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);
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
    char row[]   = "Light     ";
    u16  light;
    u8   night = 0;
    u8   duty  = 0;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN7, DIO_OUTPUT);   /* OC2 -> MOSFET gate */

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    Timer2_InitPwm();
    UART_Init();
    TWI_Init();
    Analog_Init();
    GIE_Enable();

    LCD_Init();
    LCD_WriteLine(0, "Light test");
    UART_SendString("\r\nLDR test on PA1\r\n");

    for (;;)
    {
        if (scanFlag)
        {
            scanFlag = 0;
            Analog_StartScan();
        }

        if (fadeFlag)
        {
            fadeFlag = 0;
            if (night && (duty < 255))      { duty++; Timer2_SetDuty(duty); }
            else if (!night && (duty > 0))  { duty--; Timer2_SetDuty(duty); }
        }

        if (showFlag && Analog_Ready())
        {
            showFlag = 0;
            light = Analog_Get(ANALOG_LIGHT);
            if (light < DARK_LIMIT)        { night = 1; }
            else if (light > BRIGHT_LIMIT) { night = 0; }

            PutNumber(&row[6], light);
            LCD_WriteLine(0, row);
            LCD_WriteLine(1, night ? "Night: lamps ON" : "Day");

            if (secondFlag)
            {
                secondFlag = 0;
                UART_SendString(row);
                UART_SendString(night ? "  NIGHT\r\n" : "  day\r\n");
            }
        }
    }
}
