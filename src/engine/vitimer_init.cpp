// VITimer: the clock, from the first timer's interrupt.
#include "vitimer.h"

// PC64: the registers of the PS2's first timer
#define T0_MODE ((volatile unsigned int *)0x10000010)
#define T0_COMP ((volatile unsigned int *)0x10000020)
#define INTC_TIM0 9

extern "C" {
int DisableIntc(int cause);
int EnableIntc(int cause);
int AddIntcHandler(int cause, int (*handler)(int), int next);
}

void VITimer::Init()
{
    SystemTime = 0;
    DisableIntc(INTC_TIM0);
    TimerMode = 0x5C1;
    *T0_MODE = TimerMode;
    *T0_COMP = 18750;
    HandlerID = AddIntcHandler(INTC_TIM0, Handler, -1);
    EnableIntc(INTC_TIM0);
    Ready = 1;
}
