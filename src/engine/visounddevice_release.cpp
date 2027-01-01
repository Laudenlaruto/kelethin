// srs/VISoundDevice: dropping a reference to a sound.
#include "visounddevice.h"

int VISoundDevice::ReleaseSound(int sound, VIDictionary &dictionary)
{
    VISound *s = sounds[sound];
    if (--s->users <= 0) {
        if (s->id && dictionary.Remove(*s) < 0)
            return -1;
        for (VIPlayback *p = FirstPlayback(); p;) {
            VIPlayback *next = NextPlayback(p);
            if (p->sound == sound)
                Stop(p->handle);
            p = next;
        }
        delete s;
        sounds[sound] = 0;
    }
    return 0;
}
