// Base::CStatisticTimer: a stopwatch that adds up microseconds.
#include "vitimer.h"

namespace Base {

class CStatisticTimer {
public:
    CStatisticTimer(bool start);
    double GetTime();
    unsigned long GetFraction(unsigned int count);

    unsigned long total;        // 0x00
    unsigned long started;      // 0x08
    int running;                // 0x10
};

CStatisticTimer::CStatisticTimer(bool start)
{
    total = 0;
    started = VITimer::GetTime() * 1000;
    running = start;
}

// In seconds.
double CStatisticTimer::GetTime()
{
    unsigned long time = total;
    if (running)
        time += VITimer::GetTime() * 1000 - started;
    return (double)(long)(time / 1000000);
}

unsigned long CStatisticTimer::GetFraction(unsigned int count)
{
    unsigned long time = total;
    if (running)
        time += VITimer::GetTime() * 1000 - started;
    if (!count)
        return time;
    return time / (1000000 / (unsigned long)count);
}

}
