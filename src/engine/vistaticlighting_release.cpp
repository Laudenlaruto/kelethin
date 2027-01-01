// srs/VIStaticLighting: releasing the color buffers.
#define VIARRAY_SIZE
#include "viscene.h"
#include "viraster_class.h"

int VIStaticLighting::ReleaseResources(VIRaster &raster, VIDictionary &dictionary)
{
    for (int i = 0; i < buffers.Size(); i++)
        raster.ReleaseColorBuffer(buffers[i], dictionary);
    return 0;
}
