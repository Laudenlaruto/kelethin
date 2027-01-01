// srs/VISkinSprite: changing the material palette.

#include "visprite.h"
#include "viraster_class.h"

int VISkinSprite::SetMaterialPal(int pal, VIRaster &raster, VIDictionary &dictionary)
{
    if (raster.ReleaseMaterialPal(materialPal, dictionary) < 0)
        return -1;
    materialPal = pal;
    return raster.ShareMaterialPal(pal) < 0 ? -1 : 0;
}
