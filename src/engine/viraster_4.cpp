// srs/VIRaster.
#include "viraster_class.h"

int VIRaster::ClearDMADoubleBuffer()
{
    if (dmaBuffers[0]) {
        delete[] (char *)dmaBuffers[0];
        dmaBuffers[0] = 0;
    }
    if (dmaBuffers[1]) {
        delete[] (char *)dmaBuffers[1];
        dmaBuffers[1] = 0;
    }
    return 0;
}

int VIRaster::ClearMaterialLRU()
{
    if (packets) {
        delete[] packets;
        packets = 0;
    }
    if (recentMaterials.Clear() < 0)
        return -1;
    materialCount = 0;
    return 0;
}
