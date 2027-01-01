// srs/VIEffectVolume: initialisation in a box.
#include "vieffectvolume.h"

int VIEffectVolume::Init(const VIBBox &newBox)
{
    box.min = newBox.min;
    box.max = newBox.max;
    restarted = 1;
    SetType(VIEFFECTVOLUME_NONE, -1.0f);
    f28 = 1.0f;
    changed = 1;
    density = 1.0f;
    range = 20.0f;
    from = 0;
    until = 0;
    flags = 0;
    lastTime = 0;
    return 0;
}
