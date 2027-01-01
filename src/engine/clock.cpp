// Small accessors of srs/Clock.
#include "tcpmanager.h"
#include "vitimer.h"

Clock::Clock()
{
    started = 0;
    elapsed = 0;
}

void Clock::reset()
{
    started = 0;
    elapsed = 0;
}

void Clock::start()
{
    if (!started)
        started = VITimer::GetTime();
}

long Clock::getElapsedSinceLastStart()
{
    if (started == 0)
        return 0;
    long t = VITimer::GetTime() - started;
    return t > 2000000000 ? 2000000000 : t;
}

void Clock::stop()
{
    if (started) {
        long t = VITimer::GetTime() - started;
        started = 0;
        elapsed += t > 2000000000 ? 2000000000 : t;
    }
}
