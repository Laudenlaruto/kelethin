// VISoundDevice::Play.
#include "visounddevice.h"

extern int sIopFunctionData[];

void SetIopFunction(unsigned int function, int size);

int VISoundDevice::Play(int sound, int priority, VISOUNDCLASS soundClass)
{
    if (soundClass >= 2)
        return -1;
    if (sound == -1)
        return -1;
    VISound *source = sounds[sound];
    if (!source)
        return -1;
    if (!source->IsCached())
        return -2;
    int count;
    if (source->Type() == VISound::WAVE)
        count = source->AsWave()->ChannelCount();
    else
        count = source->AsXm()->ChannelCount();
    unsigned long channels = AllocateChannels(count, priority);
    if (!channels)
        return -1;

    VIPlayback *playback;
    int handle = -1;
    int i;
    for (i = 0; i < 46; i++) {
        if (!playing[i]) {
            handle = i | (nextHandle++ << 8 & 0x7FFFFF00);
            playing[i] = playback = NewPlayback();
            break;
        }
    }
    if (handle == -1)
        return -1;
    playback->priority = priority;
    playback->sound = sound;
    playback->handle = handle;
    playback->channels = channels;
    playback->started = time;
    playback->soundClass = soundClass;
    if (source->Type() == VISound::WAVE) {
        VIWave *wave = source->AsWave();
        int left = FirstChannel(channels);
        int right = NextChannel(channels, left);
        playback->pitch = 4096;
        playback->volume = 1.0f;
        playback->pan = wave->Pan();
        int pan = (int)(playback->pan * 16383.0f);
        sIopFunctionData[0] = left;
        sIopFunctionData[1] = wave->spuAddress;
        sIopFunctionData[2] = right;
        sIopFunctionData[3] = right != -1 ? wave->spuAddress + (wave->size >> 1) : 0;
        sIopFunctionData[4] = (int)(((long)wave->rate << 12) / 48000);
        float level = wave->Volume();
        sIopFunctionData[5] = (unsigned int)(playback->volume * 16383.0f * ClassVolume(soundClass, level));
        sIopFunctionData[6] = outputMode ? pan : 0;
        SetIopFunction(2, 7);
        return handle;
    } else if (source->Type() == VISound::XM) {
        VIXm *xm = source->AsXm();
        playback->pitch = 4096;
        playback->volume = 1.0f;
        playback->pan = xm->Pan();
        int pan = (int)((playback->pan * 0.5f + 0.5f) * 255.0f);
        sIopFunctionData[0] = channels & 0xFFFFFF;
        sIopFunctionData[1] = channels >> 24;
        sIopFunctionData[2] = xm->xmAddress;
        sIopFunctionData[3] = xm->repeat;
        sIopFunctionData[4] = playback->pitch;
        float level = xm->Volume();
        sIopFunctionData[5] = (unsigned int)(playback->volume * 255.0f * ClassVolume(soundClass, level));
        sIopFunctionData[6] = outputMode ? pan : 0;
        SetIopFunction(8, 7);
        return handle;
    }
    return -1;
}
