/*
 * valve.c — gas / water shut-off valves on SG90 servos. See valve.h.
 */
#include "valve.h"
#include "dio.h"
#include "timer1.h"

static u8 valveClosed[2] = {0, 0};

/* valve number -> Timer1 channel (gas = A = PD5, water = B = PD4) */
static u8 ChannelOf(u8 valve)
{
    return (valve == VALVE_GAS) ? TIMER1_CH_A : TIMER1_CH_B;
}

void Valve_Init(void)
{
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN5, DIO_OUTPUT);   /* OC1A */
    DIO_SetPinDirection(DIO_PORTD, DIO_PIN4, DIO_OUTPUT);   /* OC1B */

    Timer1_InitServoPwm();
    Valve_Open(VALVE_GAS);
    Valve_Open(VALVE_WATER);
    Timer1_EnableChannel(TIMER1_CH_A);
    Timer1_EnableChannel(TIMER1_CH_B);
}

void Valve_Open(u8 valve)
{
    if (valve > VALVE_WATER)
    {
        return;
    }
    Timer1_SetPulseUs(ChannelOf(valve), VALVE_OPEN_US);
    valveClosed[valve] = 0;
}

void Valve_Close(u8 valve)
{
    if (valve > VALVE_WATER)
    {
        return;
    }
    Timer1_SetPulseUs(ChannelOf(valve), VALVE_CLOSED_US);
    valveClosed[valve] = 1;
}

u8 Valve_IsClosed(u8 valve)
{
    return (valve > VALVE_WATER) ? 0 : valveClosed[valve];
}
