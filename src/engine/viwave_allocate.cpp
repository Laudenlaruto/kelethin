// srs/VIWave: reserving sound processor memory and the stream buffer.
#include "visounddevice.h"

int VIWave::Allocate(VISoundDevice &device)
{
    int blocks = (samples + 27) / 28 + 1;
    blocks += Loops();
    size = blocks * channels * 16;
    spuAddress = device.AllocSpuMem(size);
    if (!spuAddress)
        return -1;
    buffer = new unsigned char[size];
    unknown44 = 0;
    unknown4C = 0;
    unknown54 = 1;
    unknown50 = 0;
    return 0;
}
