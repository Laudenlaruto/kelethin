// Small accessors of srs/VIXm.
#include "visounddevice.h"

float VIXm::Volume() const
{
    return volume;
}

void VIXm::SetVolume(float a0)
{
    volume = a0;
}

float VIXm::Pan() const
{
    return pan;
}

void VIXm::SetPan(float a0)
{
    pan = a0;
}

void VIXm::SetRepeat(int a0)
{
    repeat = a0;
}

int VIXm::ChannelCount() const
{
    return data ? ((VIXmModule *)data)->channels : 0;
}

int VIXm::IsCached()
{
    if (samplesCached && xmCached)
        return 1;
    return 0;
}
