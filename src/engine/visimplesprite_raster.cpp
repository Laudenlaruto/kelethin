// VISimpleSprite: drawing, and queries.
#include "vimath.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "vicollide.h"
#include "visprite.h"
#include "viscene.h"

int VISimpleSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags)
{
    int colors = scene.GetNextColorBuffer();
    if (colors >= 0)
        return raster.DrawPrimBuffer(primBuffer, colors, materialPal, flags);
    return raster.DrawPrimBuffer(primBuffer, materialPal, flags);
}

int VISimpleSprite::QueryIntersection(const VIBBox &box, VIQueryTriList &list, const VIMatrix44 &transform, VIScene &scene)
{
    VICollide *collide = scene.collide;
    collide->SetWorld(transform);
    return collide->QueryObj(box, list, collBuffer);
}

int VISimpleSprite::SetMaterialPalDither(int dither, VIRaster &raster)
{
    for (int i = 0; i < raster.GetMaterialPalSize(materialPal); i++)
        raster.GetMaterialPalEntry(materialPal, i)->SetDither(dither);
    return 0;
}
