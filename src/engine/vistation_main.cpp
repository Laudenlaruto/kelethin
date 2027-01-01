// station_main: the browser for finding a game, from its first screen to its last.
#include "vistation.h"

extern "C" {
int printf(const char *format, ...);
int sceGsSyncV(int mode);
}

int station_main(int mode, const char *a, char *b, char *c, const char *d, const char *e, int f)
{
    printf("creating VIStation...\n");
    VIStation station;
    printf("created VIStation\n");
    sceGsSyncV(0);
    sceGsSyncV(0);
    if (station.Init(mode, a, b, c, d, e, f) < 0)
        return -1;
    int result;
    while (!(result = station.Process()))
        printf("station_main: process\n");
    printf("station_main: free\n");
    station.Free();
    printf("station_main: free ok!\n");
    if (result == 2)
        return 1;
    return 0;
}
