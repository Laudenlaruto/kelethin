// srs/VIColorBuffer.

#include "viraster_class.h"
#include "viprimbuffer.h"

class VIDictionary;

int VIColorBuffer::Clear(VIRaster &raster, VIDictionary &dictionary)
{
    if (primBuffer != -1) {
        raster.ReleasePrimBuffer(primBuffer, dictionary);
        primBuffer = -1;
    }
    return Clear();
}
