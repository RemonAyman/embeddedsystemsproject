/*
 * Test 05: ADC, interrupt-driven. Once per second the board reads 5 channels in a
 * chain (each finished conversion starts the next one from the ADC interrupt) and
 * sends one line to the phone / laptop:
 *
 *   BG=250 (1220mV) GND=0 PA0=... PA1=... PA2=...
 *
 *   BG  = internal 1.22 V reference -> should read about 250 (1.1..1.3 V is normal)
 *   GND = internal 0 V              -> should read 0
 *   PA0..PA2 = the three analog pins (sensors later). With nothing connected they
 *              float and show random values.
 *
 * Test pins so no real GND/5V pin is needed:
 *   PA6 = output LOW  (0 V)    touch PA0/PA1/PA2 to it -> about 0
 *   PA7 = output HIGH (5 V)    touch PA0/PA1/PA2 to it -> about 1023 (5000 mV)
 */
#include "std_types.h"
#include "dio.h"
#include "gie.h"
#include "timer0.h"
#include "uart.h"
#include "adc.h"

#define NUM_CHANNELS  5

static const u8   channels[NUM_CHANNELS] = { ADC_CH_BANDGAP, ADC_CH_GND, 0, 1, 2 };
static const char *names[NUM_CHANNELS]   = { "BG=", " GND=", " PA0=", " PA1=", " PA2=" };

static volatile u16 results[NUM_CHANNELS];
static volatile u8  chainIndex = 0;
static volatile u8  chainDone  = 0;

static volatile u16 msCounter  = 0;
static volatile u8  secondFlag = 0;

static void Tick_1ms(void)
{
    msCounter++;
    if (msCounter >= 1000)
    {
        msCounter  = 0;
        secondFlag = 1;
        DIO_TogglePin(DIO_PORTC, DIO_PIN2);       /* heartbeat */
    }
}

/* ADC finished one channel: save it and start the next, or mark the chain done. */
static void OnAdcResult(u16 result)
{
    results[chainIndex] = result;
    chainIndex++;
    if (chainIndex < NUM_CHANNELS)
    {
        ADC_StartConversion(channels[chainIndex]);
    }
    else
    {
        chainDone = 1;
    }
}

static void SendNumber(u32 number)
{
    char digits[11];
    u8 count = 0;

    do
    {
        digits[count] = (char)('0' + (number % 10));
        number = number / 10;
        count++;
    } while (number > 0);

    while (count > 0)
    {
        count--;
        UART_SendByte((u8)digits[count]);
    }
}

int main(void)
{
    u8 i;

    DIO_SetPinDirection(DIO_PORTC, DIO_PIN2, DIO_OUTPUT);

    /* PA0..PA2: analog inputs, NO pull-up (a pull-up would change the reading) */
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN0, DIO_INPUT);
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN1, DIO_INPUT);
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN2, DIO_INPUT);

    /* Test sources */
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN6, DIO_OUTPUT);
    DIO_SetPinValue    (DIO_PORTA, DIO_PIN6, DIO_LOW);    /* 0 V */
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN7, DIO_OUTPUT);
    DIO_SetPinValue    (DIO_PORTA, DIO_PIN7, DIO_HIGH);   /* 5 V */

    Timer0_SetCallback(Tick_1ms);
    Timer0_Init();
    UART_Init();
    ADC_SetCallback(OnAdcResult);
    ADC_Init();
    GIE_Enable();

    UART_SendString("\r\nADC test: PA6 = 0V, PA7 = 5V test pins\r\n");

    for (;;)
    {
        /* Every second: start a new chain of conversions */
        if (secondFlag)
        {
            secondFlag = 0;
            chainIndex = 0;
            chainDone  = 0;
            ADC_StartConversion(channels[0]);
        }

        /* Chain finished: print raw value, and millivolts for the bandgap and pins */
        if (chainDone)
        {
            chainDone = 0;
            for (i = 0; i < NUM_CHANNELS; i++)
            {
                UART_SendString(names[i]);
                SendNumber(results[i]);
                if (i != 1)                                   /* skip mV for GND */
                {
                    UART_SendString("(");
                    SendNumber(((u32)results[i] * 5000UL) / 1024UL);
                    UART_SendString("mV)");
                }
            }
            UART_SendString("\r\n");
        }
    }
}
