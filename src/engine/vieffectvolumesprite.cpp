// Small accessors of srs/VIEffectVolumeSprite.
#include "vieffectvolume.h"
class VICollRay;
class VICollSphere;
class VICollide;
class VIScene;
class VISceneFilter;

int VIEffectVolumeSprite::GetInstType(VIScene & a0) const
{
    return 1;
}

int VIEffectVolumeSprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VIEffectVolumeSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}
