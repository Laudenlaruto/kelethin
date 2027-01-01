// VIPrimBuffer: an empty one, how much it needs, beginning a strip, and the vertices that are not packed.
#define VIVECT4_PROJECT
#include "../ptrint.h"
#include "vicolor.h"
#include "vimath.h"
#include "vipackedvect.h"
#include "viraster_types.h"
#include "viprimbuffer.h"

#define VIALIGN(n, to) ((n) & ((to) - 1) ? (n) - ((n) & ((to) - 1)) + (to) : (n))

int VIPrimBuffer::Clear()
{
    if (memory)
        delete[] memory;
    type = 0;
    locked = 0;
    frame = 0;
    packScale.Set(0.0f, 0.0f, 0.0f, 0.0f);
    PrimVQStart = 0;
    PrimUV0.Set(0.0f, 0.0f);
    PrimUV0S16.Set(0, 0);
    PrimUV1.Set(0.0f, 0.0f);
    PrimUV1S16.Set(0, 0);
    PrimNormal.Set(0.0f, 0.0f, 0.0f);
    PrimNormalS8.Set(0, 0, 0);
    PrimColor.Set(255, 255, 255, 255);
    PrimBones.Set(255, 255, 255, 255);
    PrimWeights.Set(0.0f, 0.0f, 0.0f, 0.0f);
    PrimWeightsS8.Set(0, 0, 0, 0);
    numMaterials = 0;
    materialsMax = 0;
    numStrips = 0;
    stripsMax = 0;
    numQWords = 0;
    numQWordsNeeded = 0;
    materials = 0;
    strips = 0;
    data = 0;
    size = 0;
    memory = 0;
    return 0;
}

int VIPrimBuffer::Begin(int primitive)
{
    switch (type) {
    case PRIMBUFFER_VUNC:
        strips[numStrips].count = 0;
        PrimVQStart = numQWords;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        break;
    case PRIMBUFFER_PACKVUNC:
        strips[numStrips].count = 0;
        PrimVQStart = numQWords;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        break;
    case PRIMBUFFER_PACKVUNCG:
        strips[numStrips].count = 0;
        PrimVQStart = numQWords;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        break;
    case PRIMBUFFER_PACKVUNBW:
        strips[numStrips].count = 0;
        PrimVQStart = numQWords;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        break;
    case PRIMBUFFER_PACKVU:
        strips[numStrips].count = 0;
        PrimVQStart = numQWords;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = 0;
        numQWords++;
        break;
    default:
        return -1;
    }
    return 0;
}

int VIPrimBuffer::Vertex(VIVect3 &at)
{
    switch (type) {
    case PRIMBUFFER_VUNC: {
        VIColor32F color;
        strips[numStrips].count++;
        data[numQWords].f[0] = at[0];
        data[numQWords].f[1] = at[1];
        data[numQWords].f[2] = at[2];
        data[numQWords].f[3] = 1.0f;
        numQWords++;
        data[numQWords].f[0] = PrimUV0.x;
        data[numQWords].f[1] = PrimUV0.y;
        data[numQWords].f[2] = 1.0f;
        data[numQWords].f[3] = 0.0f;
        numQWords++;
        data[numQWords].f[0] = PrimNormal.x;
        data[numQWords].f[1] = PrimNormal.y;
        data[numQWords].f[2] = PrimNormal.z;
        data[numQWords].f[3] = 0.0f;
        numQWords++;
        color = PrimColor;
        data[numQWords].f[0] = color.r;
        data[numQWords].f[1] = color.g;
        data[numQWords].f[2] = color.b;
        data[numQWords].f[3] = color.a;
        numQWords++;
        break;
    }
    default:
        return -1;
    }
    return 0;
}

int VIPrimBuffer::CalcDataSize(int newMaterials, int newStrips, int newVertices)
{
    switch (type) {
    case PRIMBUFFER_VUNC:
        materials = 0;
        size = newMaterials * sizeof(Material);
        strips = (Strip *)(ptrint)VIALIGN(size, 16);
        size = (ptrint)strips + newStrips * sizeof(Strip);
        data = (VIQWord *)(ptrint)VIALIGN(size, 16);
        numQWordsNeeded = newStrips * 3 + newVertices * 4;
        size = (ptrint)data + numQWordsNeeded * sizeof(VIQWord);
        size = VIALIGN(size, 16);
        break;
    case PRIMBUFFER_PACKVUNC:
        materials = 0;
        size = newMaterials * sizeof(Material);
        strips = (Strip *)(ptrint)VIALIGN(size, 16);
        size = (ptrint)strips + newStrips * sizeof(Strip);
        data = (VIQWord *)(ptrint)VIALIGN(size, 16);
        numQWordsNeeded = newStrips * 3 + newVertices * 2;
        size = (ptrint)data + numQWordsNeeded * sizeof(VIQWord);
        size = VIALIGN(size, 16);
        break;
    case PRIMBUFFER_PACKVUNCG:
        materials = 0;
        size = newMaterials * sizeof(Material);
        strips = (Strip *)(ptrint)VIALIGN(size, 16);
        size = (ptrint)strips + newStrips * sizeof(Strip);
        data = (VIQWord *)(ptrint)VIALIGN(size, 16);
        numQWordsNeeded = newStrips * 3 + newVertices * 2;
        size = (ptrint)data + numQWordsNeeded * sizeof(VIQWord);
        size = VIALIGN(size, 16);
        break;
    case PRIMBUFFER_PACKVUNBW:
        materials = 0;
        size = newMaterials * sizeof(Material);
        strips = (Strip *)(ptrint)VIALIGN(size, 16);
        size = (ptrint)strips + newStrips * sizeof(Strip);
        data = (VIQWord *)(ptrint)VIALIGN(size, 16);
        numQWordsNeeded = newStrips * 3 + newVertices * 2;
        size = (ptrint)data + numQWordsNeeded * sizeof(VIQWord);
        size = VIALIGN(size, 16);
        break;
    case PRIMBUFFER_PACKVU:
        materials = 0;
        size = newMaterials * sizeof(Material);
        strips = (Strip *)(ptrint)VIALIGN(size, 16);
        size = (ptrint)strips + newStrips * sizeof(Strip);
        data = (VIQWord *)(ptrint)VIALIGN(size, 16);
        numQWordsNeeded = newStrips * 3 + newVertices;
        size = (ptrint)data + numQWordsNeeded * sizeof(VIQWord);
        size = VIALIGN(size, 16);
        break;
    default:
        return -1;
    }
    return 0;
}
