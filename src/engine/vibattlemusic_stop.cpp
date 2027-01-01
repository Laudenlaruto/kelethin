// srs/VIBattleMusic: stopping the battle track.
#include "vibattlemusic.h"
#include "viscene.h"
#include "visounddevice.h"

int VIGetFeatureFlags();

void VIBattleMusic::Stop(bool now)
{
    if (!scene)
        return;
    VISoundDevice *sound = scene->sound;
    if (!sound)
        return;
    if (VIGetFeatureFlags() & 0x100) {
        state = 0;
        sound->StopBgm(0);
        return;
    }
    quick = now;
    if (handle == -1)
        state = 0;
    else
        state = 2;
}
