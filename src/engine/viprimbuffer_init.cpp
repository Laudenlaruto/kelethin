// VIPrimBuffer: Init and GetNumVertices.

#include "../ptrint.h"
#include "viprimbuffer.h"
#include "viraster_types.h"

class VIRaster;

int VIPrimBuffer::Init(VIRaster &raster, VIPrimBufferType newType, int newMaterials, int newStrips, int newVertices)
{
    type = newType;
    materialsMax = newMaterials;
    stripsMax = newStrips;
    if (CalcDataSize(newMaterials, newStrips, newVertices) < 0 || Allocate() < 0)
        return -1;
    materials = (Material *)(memory + (ptrint)materials);
    strips = (Strip *)(memory + (ptrint)strips);
    data = (VIQWord *)(memory + (ptrint)data);
    return 0;
}

int VIPrimBuffer::GetNumVertices() const
{
    int count = 0;
    switch (type) {
    case 0:
    case 2:
    case 4:
    case 5:
    case 8:
        for (int i = 0; i < numStrips; i++)
            count += strips[i].count;
        break;
    default:
        return -1;
    }
    return count;
}
