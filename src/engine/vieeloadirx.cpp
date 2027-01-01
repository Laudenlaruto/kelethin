// IOP module loading and movie playback helpers.
#include "vistring.h"

extern "C" {
int printf(const char *, ...);
int sprintf(char *, const char *, ...);
int sceSifLoadModule(const char *, int, const char *);
void *sceDmaGetChan(int);
void sceDmaSend(void *, void *);
}

void VIEEDMASend(int channel, void *data)
{
    void *chan = sceDmaGetChan(channel);
    if (channel == 1) {
        // PC64: a register of the PS2's DMA
        *(volatile int *)0x1000E010 = 2;
        sceDmaSend(chan, data);
    } else {
        sceDmaSend(chan, data);
    }
}
