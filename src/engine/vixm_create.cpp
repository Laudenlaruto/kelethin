// VIXm: a piece of music in the memory of the sound processor.
#include "visounddevice.h"

int VIXm::Create(VISoundDevice &newDevice, void *header, int headerSize, void *newSamples, int newSamplesSize)
{
    device = &newDevice;
    data = header;
    size = headerSize;
    samples = newSamples;
    samplesSize = newSamplesSize;
    spuAddress = device->AllocSpuMem(samplesSize);
    if (!spuAddress) {
        Destroy();
        return -1;
    }
    xmAddress = device->AllocXmMem(size);
    if (!xmAddress) {
        Destroy();
        return -1;
    }
    samplesCached = 0;
    xmCached = 0;
    return 0;
}

void VIXm::Destroy()
{
    if (data)
        delete[] (char *)data;
    if (samples)
        delete[] (char *)samples;
    if (xmAddress)
        device->FreeXmMem(xmAddress, size);
    if (spuAddress)
        device->FreeSpuMem(spuAddress, samplesSize);
}
