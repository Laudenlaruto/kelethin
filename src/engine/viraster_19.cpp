// srs/VIRaster.
#include "viraster_class.h"

VIMaterialPal *VIRaster::MaterialPal(int index)
{
    return materialPals[index];
}

VIRFont *VIRaster::Font(int index)
{
    return fonts[index];
}
