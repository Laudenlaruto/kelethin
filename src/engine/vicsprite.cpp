// Small accessors of srs/VICSprite.
#include "vicsprite.h"
class VIBBox;
class VICollRay;
class VICollide;
class VIMatrix44;
class VIQueryTriList;
class VIScene;
class VISceneFilter;

int VICSprite::GetInstType(VIScene & a0) const
{
    return 1;
}

int VICSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VICSprite::QueryIntersection(VIBBox const & a0, VIQueryTriList & a1, VIMatrix44 const & a2, VIScene & a3)
{
    return 0;
}

int VICSprite::SetIsPlayer(int isPlayer)
{
    if (isPlayer)
        flags |= 4;
    else
        flags &= ~4;
    return 0;
}
