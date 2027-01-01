// Small accessors of srs/VIParticleSprite.
#include "viparticlesprite.h"
class VICollRay;
class VICollSphere;
class VICollide;
class VIScene;
class VISceneFilter;

int VIParticleSprite::GetInstType(VIScene & a0) const
{
    return 1;
}

int VIParticleSprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VIParticleSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}
