/*
 * analog.c — HAL analog scanner over the MCAL ADC driver. See analog.h.
 */
#include "std_types.h"
#include "dio.h"
#include "adc.h"
#include "gie.h"
#include "analog.h"

#define AVERAGE_COUNT   4            /* readings averaged per sensor */

/* ADC channel of each sensor (index = ANALOG_GAS / LIGHT / SOIL) */
static const u8 analogChannel[ANALOG_COUNT] = { 0, 1, 2 };

static volatile u16 history[ANALOG_COUNT][AVERAGE_COUNT];   /* last 4 raw readings */
static volatile u16 average[ANALOG_COUNT];                   /* what Analog_Get returns */
static volatile u8  historyPos  = 0;     /* where the next reading of a scan goes */
static volatile u8  scanSensor  = 0;     /* which sensor the ADC is reading now */
static volatile u8  scanRunning = 0;
static volatile u8  scansDone   = 0;     /* counts up to AVERAGE_COUNT, then stays */

/* Called from the ADC interrupt with each finished reading */
static void Analog_OnResult(u16 result)
{
    u8  i;
    u16 sum = 0;

    history[scanSensor][historyPos] = result;
    for (i = 0; i < AVERAGE_COUNT; i++)
    {
        sum += history[scanSensor][i];        /* max 4 x 1023 = 4092: fits in u16 */
    }
    average[scanSensor] = sum / AVERAGE_COUNT;

    scanSensor++;
    if (scanSensor < ANALOG_COUNT)
    {
        ADC_StartConversion(analogChannel[scanSensor]);     /* next sensor */
    }
    else
    {
        /* all sensors read: this scan is finished */
        scanRunning = 0;
        historyPos++;
        if (historyPos >= AVERAGE_COUNT)
        {
            historyPos = 0;
        }
        if (scansDone < AVERAGE_COUNT)
        {
            scansDone++;
        }
    }
}

void Analog_Init(void)
{
    /* Analog pins: input, NO pull-up (a pull-up would add current and change the reading) */
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN0, DIO_INPUT);
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN1, DIO_INPUT);
    DIO_SetPinDirection(DIO_PORTA, DIO_PIN2, DIO_INPUT);

    ADC_SetCallback(Analog_OnResult);
    ADC_Init();
}

void Analog_StartScan(void)
{
    if (scanRunning)
    {
        return;
    }
    scanRunning = 1;
    scanSensor  = 0;
    ADC_StartConversion(analogChannel[0]);
}

u16 Analog_Get(u8 sensor)
{
    u16 value;
    u8  state;

    if (sensor >= ANALOG_COUNT)
    {
        return 0;
    }
    /* u16 = 2 bytes: block the ADC interrupt while copying so we never read
       half an old value and half a new one */
    state = GIE_SaveAndDisable();
    value = average[sensor];
    GIE_Restore(state);
    return value;
}

u8 Analog_Ready(void)
{
    return (scansDone >= AVERAGE_COUNT);
}
