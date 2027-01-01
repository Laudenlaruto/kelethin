// Small accessors of srs/VINameSprite.
#include "visprite.h"
class VICollRay;
class VICollSphere;
class VICollide;
class VIPickSegment;
class VIRaster;
class VIScene;
class VISceneFilter;

extern "C" char *strncpy(char *, const char *, __SIZE_TYPE__);

#include "viparticle.h"

int VINameSprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VINameSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VINameSprite::Pick(VIPickSegment & a0, VISceneFilter & a1, VIScene & a2, VIRaster & a3)
{
    return 0;
}

int VINameSprite::SetName(const char *a0)
{
    strncpy(&name[0], a0, 0x1F);
    name[31] = 0;
    return 0;
}

int VINameSprite::SetColor(const VIColor32F &a0)
{
    color = a0;
    return 0;
}
