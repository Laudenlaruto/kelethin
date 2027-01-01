// Small accessors of srs/VISprite.
#include "visprite.h"
class VIBBox;
class VICamera;
class VICollRay;
class VICollSphere;
class VICollide;
class VIDictionary;
class VIMatrix44;
class VIPickSegment;
class VIQueryTriList;
class VIRaster;
class VIScene;
class VISceneFilter;
class VISoundDevice;

int VISprite::GetInstType(VIScene & a0) const
{
    return 0;
}

int VISprite::Raster(VICamera & a0, VIScene & a1, VIRaster & a2, unsigned int a3)
{
    return 0;
}

int VISprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VISprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VISprite::Pick(VIPickSegment & a0, VISceneFilter & a1, VIScene & a2, VIRaster & a3)
{
    return 0;
}

int VISprite::QueryIntersection(VIBBox const & a0, VIQueryTriList & a1, VIMatrix44 const & a2, VIScene & a3)
{
    return 0;
}

int VISprite::Copy(VIScene & a0, VIRaster * a1, VISoundDevice * a2, VICollide & a3, int a4)
{
    return -1;
}

int VISprite::Release(VIScene & a0, VIDictionary & a1, VIRaster * a2, VISoundDevice * a3, VICollide & a4)
{
    return -1;
}
