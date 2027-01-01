// VIWave: Create.
#include "visounddevice.h"

int VIWave::Create(VISoundDevice &newDevice, int newChannels, int unused, int newFrames, int newLoopStart)
{
    channels = newChannels >= 2 ? 2 : newChannels > 0 ? newChannels : 1;
    sampleSize = 4;
    format = 1;
    samples = newFrames;
    loopStart = newLoopStart;
    device = &newDevice;
    SetVolume(1.0f);
    SetPan(0.0f);
    if (Allocate(newDevice) < 0)
        return -1;
    cached = 0;
    return 0;
}
