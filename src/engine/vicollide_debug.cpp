// VICollide: a query against one of its buffers, and what they take.
#include "vicontainers.h"
#include "vimath.h"
#include "vicollide.h"

extern "C" int printf(const char *format, ...);

class VIQueryTriList;

int VICollide::QueryObj(const VIBBox &box, VIQueryTriList &list, int index)
{
    VIBBox local;
    VICollBuffer *buffer = buffers[index];
    box.Transform(inverse, local);
    return Query(box, local, list, *buffer);
}

int VICollide::DebugResources()
{
    int size = 0;
    int prims = 0;
    for (int i = buffers.Begin(); i != buffers.End(); i = buffers.Next(i)) {
        VICollBuffer *buffer = buffers[i];
        size += buffer->dataSize + sizeof(VICollBuffer);
        prims += buffer->numStrips;
    }
    printf("CollBuffers: %d\n", buffers.Size());
    printf("CollBuffers Prims: %d\n", prims);
    printf("CollBuffers Size: %d\n", size);
    return size;
}
