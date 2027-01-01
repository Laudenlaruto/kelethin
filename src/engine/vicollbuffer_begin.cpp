// srs/VICollBuffer: emptying it and beginning a strip; adding one to the collision world.

#include "vicollide.h"
#include "vicontainers.h"

int VICollBuffer::Clear()
{
    if (data)
        delete[] data;
    type = 0;
    locked = 0;
    scale = 0;
    currentGroup = 0;
    currentFlora = -1;
    numFaces = 0;
    facesMax = 0;
    numStrips = 0;
    stripsMax = 0;
    numVertices = 0;
    verticesMax = 0;
    faces = 0;
    strips = 0;
    vertices = 0;
    dataSize = 0;
    data = 0;
    return 0;
}

int VICollBuffer::Begin(int material)
{
    switch (type) {
    case 1:
        strips[numStrips].material = material;
        strips[numStrips].count = 0;
        break;
    case 0:
        strips[numStrips].material = material;
        strips[numStrips].count = 0;
        break;
    case 3:
        strips[numStrips].material = material;
        strips[numStrips].count = 0;
        break;
    default:
        return -1;
    }
    return 0;
}

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__) throw();
#endif

int VICollide::CreateCollBuffer(int share)
{
    VICollBuffer *buffer = new VICollBuffer;
    if (!buffer)
        return -1;
    int it = buffers.Add(buffer);
    if (it < 0)
        return -1;
    if (share)
        buffer->users++;
    return it;
}
