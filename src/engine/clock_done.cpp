// srs/Clock: the time now, and whether enough of it has gone by.
#include "tcpmanager.h"
#include "vitimer.h"

long Clock::getCurTime()
{
    return VITimer::GetTime();
}

inline long smaller(long a, long b)
{
    return a > b ? b : a;
}

bool Clock::isDone(unsigned int milliseconds)
{
    if (started == 0)
        return 0;
    return smaller(VITimer::GetTime() - started, 2000000000) + elapsed >= milliseconds;
}
