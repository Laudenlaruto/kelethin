// VISoundDevice: SetOutputMode, and what the driver of the IOP is asked to do. The class is partial.
#include "visounddevice.h"

void VISoundDevice::SetOutputMode(int mode)
{
    outputMode = mode;
    VIPlayback *playback = FirstPlayback();
    while (playback) {
        SetPan(playback->handle, playback->pan);
        playback = NextPlayback(playback);
    }
}

struct IopFunctions {
    int count;                  // 0x00
    int data[1];                // 0x04: for each its number, the size of its data, and the data
};
extern IopFunctions sSend __asm__("sSend_011EDB00");
extern int sIopFunctionData[];

int *FindIopFunction(unsigned int function);
void SetIopFunction(unsigned int function, int size);

// Added to the call that waits to be sent, if there is one.
void VISoundDevice::StopChannels(unsigned long channels)
{
    int *data = FindIopFunction(4);
    if (data) {
        data[0] |= (int)(channels & 0xffffff);
        data[1] |= (int)(channels >> 24);
    } else {
        sIopFunctionData[0] = channels & 0xffffff;
        sIopFunctionData[1] = channels >> 24;
        SetIopFunction(4, 2);
    }
}

int *FindIopFunction(unsigned int function)
{
    int *p = &sSend.count;
    int count = *p++;
    for (int i = 0; i < count; i++) {
        unsigned int number = *p;
        p++;
        int size = *p;
        p++;
        if (function == number)
            return p;
        p += size;
    }
    return 0;
}
