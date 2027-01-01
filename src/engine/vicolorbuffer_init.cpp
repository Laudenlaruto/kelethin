// VIColorBuffer: its size, and the buffer it takes its colours to.

#include "../ptrint.h"
#include "viraster_types.h"
#include "viprimbuffer.h"
#include "viraster_class.h"

// To the next 16 bytes.
static inline int Align16(int size)
{
    int rest = size & 15;
    return rest ? size - rest + 16 : size;
}

int VIColorBuffer::CalcDataSize(VIPrimBuffer &buffer)
{
    if (buffer.type != 2)
        return -1;
    size = 0;
    materials = 0;
    size += buffer.numMaterials * 8;
    size = Align16(size);
    tags = (_sceDmaTag *)(ptrint)size;
    tagsMax = buffer.numStrips * 2 + buffer.numMaterials;
    size += tagsMax * 16;       // PC64: a tag takes 24 bytes here: too small
    size = Align16(size);
    qwordsMax = 0;
    for (int i = 0; i < buffer.numStrips; i++) {
        int count = buffer.strips[i].count + 4;
        if (count % 4 == 0)
            qwordsMax += count / 4;
        else
            qwordsMax += count / 4 + 1;
    }
    data = (VIQWord *)(ptrint)size;
    size += qwordsMax * 16;
    size = Align16(size);
    return 0;
}

int VIColorBuffer::Init(int newBuffer, VIRaster &raster)
{
    primBuffer = newBuffer;
    if (raster.SharePrimBuffer(newBuffer) < 0)
        return -1;
    if (CalcDataSize(*raster.PrimBuffer(newBuffer)) < 0)
        return -1;
    if (Allocate() < 0)
        return -1;
    materials = (Material *)(memory + (ptrint)materials);
    tags = (_sceDmaTag *)(memory + (ptrint)tags);
    data = (VIQWord *)(memory + (ptrint)data);
    return 0;
}

int VIColorBuffer::Lock(VIRaster &raster)
{
    if (locked)
        return -1;
    locked = 1;
    pBuildSource = raster.PrimBuffer(primBuffer);
    pBuildDMATag = tags + numTags;
    BuildVQSource = 0;
    BuildI = 0;
    BuildM = -1;
    BuildMLeft = 0;
    BuildP = -1;
    BuildPLeft = 0;
    return 0;
}
