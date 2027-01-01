// Unit main/soundFlushCommandBuffer: soundSleep.
#include "sound.h"

extern "C" int sceSifFreeIopHeap(int addr);

extern int streamAllocation[];  // 3 IOP heap blocks

// Frees the IOP heap blocks of the streams, clears the streams and tells the IOP sound driver to sleep (0xA0).
void soundSleep(void)
{
    int *p = streamAllocation;
    int i = 2;
    do {
        i--;
        if (*p != 0) {
            sceSifFreeIopHeap(*p);
            *p = 0;
        }
        p++;
    } while (i >= 0);
    for (int j = 0; j < 3; j++) {
        stream[j].iopBuffer = 0;
        stream[j].iopSize = 0;
    }
    StreamRequest *request = &sbuffin;
    sceSifCallRpc(gCd, 0xA0, 0, request, 0, sbuff_007DD840, 0x40, 0, 0);
}
