// patchSortedListWithLocalTime (unit main/convertPointersToIndicies): converts each sortedDir entry's two RTC stamps to local time.
#include "sdk.h"

extern sceMcTblGetDir sortedDir[];
extern sceCdCLOCK sortedTimes[][2];
extern int sortedDirCount;
extern "C" void sceScfGetLocalTimefromRTC(sceCdCLOCK *rtc);

static inline unsigned char bcd(unsigned int v)
{
    return (v / 10 << 4) | v % 10;
}

// the year byte is built remainder-first in retail
static inline unsigned char bcdYear(unsigned int v)
{
    return v % 10 | (v / 10 << 4);
}

void patchSortedListWithLocalTime(void)
{
    int i = 0;
    if (i >= sortedDirCount)
        return;
    sceMcTblGetDir *dir = sortedDir;
    for (; i < sortedDirCount; i++) {
        sceMcTblGetDir *e = &dir[i];
        sceCdCLOCK c;
        c.stat = 0;
        c.second = 0;
        c.minute = bcd(e->modify.min);
        c.hour = bcd(e->modify.hour);
        c.day = bcd(e->modify.day);
        c.month = bcd(e->modify.month);
        c.year = bcdYear(e->modify.year % 100);
        sceScfGetLocalTimefromRTC(&c);
        sortedTimes[i][0] = c;
        c.stat = 0;
        c.second = 0;
        c.minute = bcd(e->create.min);
        c.hour = bcd(e->create.hour);
        c.day = bcd(e->create.day);
        c.month = bcd(e->create.month);
        c.year = bcdYear(e->create.year % 100);
        sceScfGetLocalTimefromRTC(&c);
        sortedTimes[i][1] = c;
    }
}
