// Small accessors of srs/VIPointSprite.
#include "visprite.h"
class VICollRay;
class VICollSphere;
class VICollide;
class VIScene;
class VISceneFilter;

int VIPointSprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VIPointSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}
