// srs/VISoundDevice: the volume of one sound class.
#include "visounddevice.h"

void VISoundDevice::SetSoundClassVolume(VISOUNDCLASS soundClass, float volume)
{
    classVolume[soundClass] = volume;
    for (VIPlayback *p = FirstPlayback(); p; p = NextPlayback(p)) {
        if (p->soundClass == soundClass)
            SetVolume(p->handle, p->volume);
    }
}
