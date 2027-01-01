// srs/VISoundDevice.
#include "visounddevice.h"

VIPlayback *VISoundDevice::NewPlayback()
{
    VIPlayback *playback = (VIPlayback *)free.RemHead();
    if (playback)
        active.AddTail(playback);
    return playback;
}
