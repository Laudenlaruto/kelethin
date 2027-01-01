// VIRaster: vertices written one at a time, and the end of a strip or fan of them.
#include "vimath.h"
#include "vicolor.h"
#include "viraster_types.h"
#include "viraster_class.h"

int VIRaster::Vertex(const VIVect2I &at)
{
    vertex->f[0] = (at.x - middleX + 0.5f) * scaleX;
    vertex->f[1] = (at.y - middleY + 0.5f) * -scaleY;
    vertex->f[2] = 0.0f;
    vertex->f[3] = 1.0f;
    vertex++;
    vertex->f[0] = uv.x;
    vertex->f[1] = uv.y;
    vertex->f[2] = 1.0f;
    vertex->f[3] = 0.0f;
    vertex++;
    vertex->f[0] = normal.x;
    vertex->f[1] = normal.y;
    vertex->f[2] = normal.z;
    vertex->f[3] = 0.0f;
    vertex++;
    vertex->f[0] = color.r;
    vertex->f[1] = color.g;
    vertex->f[2] = color.b;
    vertex->f[3] = color.a;
    vertex++;
    vertexCount++;
    return 0;
}

int VIRaster::Vertex(const VIVect2 &at)
{
    vertex->f[0] = (at.x - middleX + 0.5f) * scaleX;
    vertex->f[1] = (at.y - middleY + 0.5f) * -scaleY;
    vertex->f[2] = 0.0f;
    vertex->f[3] = 1.0f;
    vertex++;
    vertex->f[0] = uv.x;
    vertex->f[1] = uv.y;
    vertex->f[2] = 1.0f;
    vertex->f[3] = 0.0f;
    vertex++;
    vertex->f[0] = normal.x;
    vertex->f[1] = normal.y;
    vertex->f[2] = normal.z;
    vertex->f[3] = 0.0f;
    vertex++;
    vertex->f[0] = color.r;
    vertex->f[1] = color.g;
    vertex->f[2] = color.b;
    vertex->f[3] = color.a;
    vertex++;
    vertexCount++;
    return 0;
}

int VIRaster::Vertex(const VIVect3 &at)
{
    vertex->f[0] = at.x;
    vertex->f[1] = at.y;
    vertex->f[2] = at.z;
    vertex->f[3] = 1.0f;
    vertex++;
    vertex->f[0] = uv.x;
    vertex->f[1] = uv.y;
    vertex->f[2] = 1.0f;
    vertex->f[3] = 0.0f;
    vertex++;
    vertex->f[0] = normal.x;
    vertex->f[1] = normal.y;
    vertex->f[2] = normal.z;
    vertex->f[3] = 0.0f;
    vertex++;
    vertex->f[0] = color.r;
    vertex->f[1] = color.g;
    vertex->f[2] = color.b;
    vertex->f[3] = color.a;
    vertex++;
    vertexCount++;
    return 0;
}

// A tag of that many quadwords, which are behind it already.
static inline void EndTag(_sceDmaTag **tag, int count)
{
    (*tag)->id = 0x10;
    (*tag)->next = 0;
    (*tag)->count = count;
    *tag += count + 1;
}

int VIRaster::EndTriStrip()
{
    vertex->i[0] = 0;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = RStripOffset | 0x14000000;
    vertex++;
    int count = vertex - first;
    vertex = first;
    vertex->i[0] = 0;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = (count - 2) << 16 | 0x6C008000;
    vertex++;
    vertex->i[0] = vertexCount;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = 0;
    vertex++;
    EndTag(&dmaTag, count);
    building = 0;
    FlushDMABufferIfFull();
    return 0;
}

int VIRaster::EndTriFan()
{
    vertex->i[0] = 0;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = RFanOffset | 0x14000000;
    vertex++;
    int count = vertex - first;
    vertex = first;
    vertex->i[0] = 0;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = (count - 2) << 16 | 0x6C008000;
    vertex++;
    vertex->i[0] = vertexCount;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = 0;
    vertex++;
    EndTag(&dmaTag, count);
    building = 0;
    FlushDMABufferIfFull();
    return 0;
}
