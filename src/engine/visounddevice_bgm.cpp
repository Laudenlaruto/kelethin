// srs/VISoundDevice: dropping a queued background music track.
#include "visounddevice.h"

extern "C" int strcmp(const char *a, const char *b);

void VISoundDevice::StopBgm(int track)
{
    if (bgmNames[track][0] && !strcmp(bgmPlaying, bgmNames[track]))
        bgmFade = -1;
    bgmNames[track][0] = 0;
}
