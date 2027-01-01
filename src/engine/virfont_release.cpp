// srs/VIRFont: releasing a font's material and surface.

#include "viraster_class.h"
#include "virfont.h"

class VIDictionary;

int VIRFont::ReleaseResources(VIRaster &raster, VIDictionary &dictionary)
{
    if (raster.ReleaseMaterial(material, dictionary) < 0)
        return -1;
    if (raster.ReleaseSurface(surface, dictionary) < 0)
        return -1;
    return 0;
}
