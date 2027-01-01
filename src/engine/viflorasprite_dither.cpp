// srs/VIFloraSprite: dithering of all its materials.

#include "vimaterial.h"
#include "viraster_class.h"
#include "visprite.h"

int VIFloraSprite::SetMaterialPalDither(int on, VIRaster &raster)
{
    for (int i = 0; i < raster.GetMaterialPalSize(materialPal); i++)
        raster.GetMaterialPalEntry(materialPal, i)->SetDither(on);
    return 0;
}
