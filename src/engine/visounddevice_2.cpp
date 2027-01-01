// srs/VISoundDevice.
#include "visounddevice.h"

void VISoundDevice::DeletePlayback(VIPlayback *playback)
{
    playback->Remove();
    free.AddTail(playback);
}
