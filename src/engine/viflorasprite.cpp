// Small accessors of srs/VIFloraSprite.
#include "visprite.h"
#include "vicamera.h"
#include "viraster_class.h"
class VICollRay;
class VICollSphere;
class VICollide;
class VIScene;
class VISceneFilter;

class VICamera;
class VIScene;
class VIPickSegment;
class VISceneFilter;
class VIDictionary;

int VIFloraSprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VIFloraSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VIFloraSprite::GetPrimBuffer() const
{
    return primBuffer;
}

int VIFloraSprite::GetMaterialPal() const
{
    return materialPal;
}

int VIFloraSprite::Raster(VICamera &a0, VIScene &a1, VIRaster &a2, unsigned int a3)
{
    return a2.DrawPrimBuffer(primBuffer, materialPal, a3);
}

int VIFloraSprite::Pick(VIPickSegment &a0, VISceneFilter &a1, VIScene &a2, VIRaster &a3)
{
    return a3.PickPrimBuffer(a0, primBuffer, materialPal);
}

int VIFloraSprite::SetMaterialPal(int pal, VIDictionary &dict, VIRaster &raster)
{
    raster.ReleaseMaterialPal(materialPal, dict);
    materialPal = pal;
    raster.ShareMaterialPal(pal);
    return 0;
}
