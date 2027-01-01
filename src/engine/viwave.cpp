// Small accessors of srs/VIWave.
#include "visounddevice.h"

int VIWave::Format() const
{
    return format;
}

int VIWave::ChannelCount() const
{
    return channels;
}

int VIWave::SampleSize() const
{
    return sampleSize;
}

int VIWave::SampleFrameCount() const
{
    return samples;
}

float VIWave::Volume() const
{
    return volume;
}

void VIWave::SetVolume(float a0)
{
    volume = a0;
}

float VIWave::Pan() const
{
    return pan;
}

void VIWave::SetPan(float a0)
{
    pan = a0;
}

int VIWave::IsCached()
{
    return cached != 0;
}

int VIWave::SampleRate() const
{
    return rate;
}

void VIWave::SetSampleRate(int a0)
{
    rate = a0;
}

int VIWave::LockBuffer(unsigned char **out)
{
    if (!buffer)
        return -1;
    *out = (unsigned char *)buffer;
    return 0;
}

int VIWave::UnlockBuffer()
{
    if (!buffer)
        return -1;
    cached = 0;
    return 0;
}
