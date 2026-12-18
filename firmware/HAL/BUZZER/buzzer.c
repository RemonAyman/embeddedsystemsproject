/*
 * buzzer.c — SFM-20B active buzzer on PB0 (via BC547). See buzzer.h.
 */
#include "buzzer.h"
#include "dio.h"

#define BUZZER_PORT  DIO_PORTB
#define BUZZER_PIN   DIO_PIN0

static volatile u8  buzzerMode  = BUZZER_OFF;
static volatile u16 buzzerTimer = 0;   /* ms spent in the current on/off phase */
static volatile u8  buzzerIsOn  = 0;   /* current pin state */

static void SetPin(u8 on)
{
    buzzerIsOn = on;
    DIO_SetPinValue(BUZZER_PORT, BUZZER_PIN, on ? DIO_HIGH : DIO_LOW);
}

void Buzzer_Init(void)
{
    DIO_SetPinDirection(BUZZER_PORT, BUZZER_PIN, DIO_OUTPUT);
    buzzerMode = BUZZER_OFF;
    SetPin(0);
}

void Buzzer_SetMode(u8 mode)
{
    if (mode == buzzerMode && mode != BUZZER_CHIRP)
    {
        return;                 /* same pattern already running: don't restart it */
    }
    buzzerMode  = mode;
    buzzerTimer = 0;
    SetPin(mode != BUZZER_OFF); /* every pattern starts with the sound ON */
}

u8 Buzzer_GetMode(void)
{
    return buzzerMode;
}

void Buzzer_Tick1ms(void)
{
    u16 phaseMs;

    switch (buzzerMode)
    {
        case BUZZER_FAST:  phaseMs = 150; break;
        case BUZZER_SLOW:  phaseMs = 500; break;
        case BUZZER_CHIRP:
            buzzerTimer++;
            if (buzzerTimer >= 100)
            {
                buzzerMode = BUZZER_OFF;
                SetPin(0);
            }
            return;
        default:           return;   /* OFF and CONTINUOUS: nothing changes over time */
    }

    buzzerTimer++;
    if (buzzerTimer >= phaseMs)
    {
        buzzerTimer = 0;
        SetPin(!buzzerIsOn);           /* flip between ON and OFF phases */
    }
}
