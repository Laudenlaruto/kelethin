// srs/VIRFont.

#include "virfont.h"

class VIRaster;

int VIRFont::Unlock(VIRaster &raster)
{
    if (!locked)
        return -1;
    locked = 0;
    return ResetCache(raster) < 0 ? -1 : 0;
}
