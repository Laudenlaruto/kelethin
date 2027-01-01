// srs/VIEffectVolume: changing the effect type.
#include "vieffectvolume.h"

void VIEffectVolume::SetType(VIEffectVolumeType newType, float newDensity)
{
    DetachAllResources();
    FreeParticles();
    type = newType;
    if (newDensity >= 0.0f)
        density = newDensity;
    changed = 1;
}
