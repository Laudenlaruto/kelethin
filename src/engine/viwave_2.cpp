// srs/VIWave.
#include "visounddevice.h"

int VIWave::Deallocate()
{
    if (buffer)
        delete[] (unsigned char *)buffer;
    if (spuAddress)
        device->FreeSpuMem(spuAddress, size);
    buffer = 0;
    return -1;
}
