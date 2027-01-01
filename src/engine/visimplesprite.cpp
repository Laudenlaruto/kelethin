// Small accessors of srs/VISimpleSprite.

#include "visprite.h"
#include "vicollide.h"
#include "viraster_class.h"

int VISimpleSprite::GetPrimBuffer() const
{
    return primBuffer;
}

int VISimpleSprite::GetMaterialPal() const
{
    return materialPal;
}

int VISimpleSprite::Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide)
{
    return collide.CollideObj(sphere, collBuffer);
}

int VISimpleSprite::Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide)
{
    return collide.CollideObj(ray, collBuffer);
}

int VISimpleSprite::SetMaterialPal(int pal, VIDictionary &dict, VIRaster &raster)
{
    raster.ReleaseMaterialPal(materialPal, dict);
    materialPal = pal;
    raster.ShareMaterialPal(pal);
    return 0;
}
