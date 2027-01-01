// srs/VIFader.
#include "vifader.h"
#include "viraster_class.h"

class VIDictionary;

void VIFader::Free()
{
    if (raster) {
        if (material >= 0)
            raster->ReleaseMaterial(material, *dictionary);
    }
    raster = 0;
    material = -1;
}
