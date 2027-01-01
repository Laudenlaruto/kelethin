// Small accessors of srs/VISkinSprite.
#include "visprite.h"
#include "viraster_class.h"

int VISkinSprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VISkinSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VISkinSprite::GetMaterialPal() const
{
    return materialPal;
}

int VISkinSprite::Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster)
{
    return raster.PickPrimBuffer(segment, primBuffer, materialPal);
}
