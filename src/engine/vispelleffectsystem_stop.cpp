// srs/VISpellEffectSystem: stopping a playback. Partial classes.
#include "vispelleffect.h"

void VISpellEffectSystem::Stop(int id)
{
    VISpellEffectPbi *pb = Playback(id);
    if (pb) {
        if (pb->driver)
            delete pb->driver;
        active[pb->slot % MaxActive()] = 0;
        DeletePlayback(pb);
    }
}
