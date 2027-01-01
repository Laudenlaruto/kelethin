// VICollBuffer: its vertices of 16 bits, and how much memory the tables need.
#include "../ptrint.h"
#include "vimath.h"
#include "vipackedvect.h"
#include "vicollide.h"

int VICollBuffer::Vertex(VIVect3S16 &at)
{
    switch (type) {
    case COLLBUFFER_PACKV:
        ((VIVect3S16 *)vertices)[numVertices] = at;
        numVertices++;
        strips[numStrips].count++;
        break;
    case COLLBUFFER_PACKVGF: {
        VertexPackVGF *packed = (VertexPackVGF *)vertices;
        VertexPackVGF &to = packed[numVertices];
        to.at.x = at.x;
        to.at.y = at.y;
        to.at.z = at.z;
        to.group = currentGroup;
        packed[numVertices].flora = currentFlora;
        numVertices++;
        strips[numStrips].count++;
        break;
    }
    default:
        return -1;
    }
    return 0;
}

int VICollBuffer::CalcDataSize()
{
    switch (type) {
    case COLLBUFFER_V:
        faces = 0;
        strips = (Strip *)(facesMax * sizeof(Face));
        vertices = (void *)((ptrint)strips + stripsMax * sizeof(Strip));
        dataSize = (ptrint)vertices + verticesMax * sizeof(VIVect3);
        break;
    case COLLBUFFER_PACKV:
        faces = 0;
        strips = (Strip *)(facesMax * sizeof(Face));
        vertices = (void *)((ptrint)strips + stripsMax * sizeof(Strip));
        dataSize = (ptrint)vertices + verticesMax * sizeof(VIVect3S16);
        break;
    case COLLBUFFER_PACKVGF:
        faces = 0;
        strips = (Strip *)(facesMax * sizeof(Face));
        vertices = (void *)((ptrint)strips + stripsMax * sizeof(Strip));
        dataSize = (ptrint)vertices + verticesMax * sizeof(VertexPackVGF);
        break;
    default:
        return -1;
    }
    return 0;
}
