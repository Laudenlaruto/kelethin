// srs/VIStaticLighting: one more user for each of its color buffers.
#define VIARRAY_SIZE
#include "viscene.h"
#include "viraster_class.h"

int VIStaticLighting::ShareResources(VIRaster &raster)
{
    for (int i = 0; i < buffers.Size(); i++)
        raster.ShareColorBuffer(buffers[i]);
    return 0;
}
