// srs/VIRaster.
#include "viraster.h"

int VIRaster::ShareMaterialPal(int index)
{
    materialPals[index]->users++;
    return 0;
}

int VIRaster::ShareFont(int index)
{
    fonts[index]->users++;
    return 0;
}
