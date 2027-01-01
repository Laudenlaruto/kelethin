// VITimeOfDay::GetLocalTime: the clock of the console as text.
#include "vistring.h"
#include "scecd.h"
#include "vitimeofday.h"

extern "C" {
void sceScfGetLocalTimefromRTC(sceCdCLOCK *clock);
}

#define FROM_BCD(value) (((value) >> 4) * 10 + ((value) & 15))

int VITimeOfDay::GetLocalTime(char *text, int size)
{
    sceCdCLOCK clock;
    sceCdReadClock(&clock);
    sceScfGetLocalTimefromRTC(&clock);
    int month = FROM_BCD(clock.month);
    int day = FROM_BCD(clock.day);
    int year = FROM_BCD(clock.year);
    int hour = FROM_BCD(clock.hour);
    int minute = FROM_BCD(clock.minute);
    int second = FROM_BCD(clock.second);
    VIString::snprintf(text, size, "%s %s %d %02d:%02d:%02d 20%02d", GetDayOfWeek(month, day, year), GetMonth(month), day, hour, minute, second, year);
    return 0;
}
