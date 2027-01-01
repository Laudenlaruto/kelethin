// srs/VISpellEffect.
#include "vispelleffect.h"

int VISpellEffect::Destroy()
{
    if (!scene)
        return -1;
    casterEvents.Destroy();
    targetEvents.Destroy();
    otherEvents.Destroy();
    scene = 0;
    return 0;
}
