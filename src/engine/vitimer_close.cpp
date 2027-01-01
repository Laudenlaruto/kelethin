// VITimer shutdown.
#include "vitimer.h"

extern "C" {
int DisableIntc(int cause);
int RemoveIntcHandler(int cause, int handler);
int EnableIntc(int cause);
}

void VITimer::Close()
{
    Ready = 0;
    DisableIntc(9);
    RemoveIntcHandler(9, HandlerID);
    EnableIntc(9);
}
