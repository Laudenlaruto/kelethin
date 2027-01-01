// VIPrimBuffer: writing a packed vertex and closing a strip of the display list.
#include "vicolor.h"
#include "vipackedvect.h"
#include "viraster_types.h"
#include "viraster_class.h"
#include "viprimbuffer.h"
#include "viprimvertex.h"

int VIPrimBuffer::Vertex(VIVect3S16 &v)
{
    switch (type) {
    case PRIMBUFFER_PACKVUNC: {
        VIPrimVertexPackVUNC *p = (VIPrimVertexPackVUNC *)&data[numQWords];
        p->code = (strips[numStrips].count * 4 + 1) | 0x6D028000;
        p->at.x = v[0];
        p->at.y = v[1];
        p->at.z = v[2];
        p->group = (short)(1.0f / packScale.x);
        p->uv.x = PrimUV0S16.x;
        p->uv.y = PrimUV0S16.y;
        p->oneUV = (short)(1.0f / packScale.y);
        p->unknown12 = 0;
        p->code2 = (strips[numStrips].count * 4 + 3) | 0x6E028000;
        p->normal.x = PrimNormalS8.x;
        p->normal.y = PrimNormalS8.y;
        p->normal.z = PrimNormalS8.z;
        p->unknown1B = 0;
        VIColor32 *color = &p->color;
        color->r = PrimColor.r >> 1;
        color->g = PrimColor.g >> 1;
        color->b = PrimColor.b >> 1;
        color->a = PrimColor.a >> 1;
        strips[numStrips].count++;
        numQWords += 2;
        break;
    }
    case PRIMBUFFER_PACKVUNCG: {
        VIPrimVertexPackVUNC *p = (VIPrimVertexPackVUNC *)&data[numQWords];
        p->code = (strips[numStrips].count * 4 + 1) | 0x6D028000;
        p->at = v;
        p->group = PrimVertexGroup;
        p->uv.x = PrimUV0S16.x;
        p->uv.y = PrimUV0S16.y;
        p->oneUV = (short)(1.0f / packScale.y);
        p->unknown12 = 0;
        p->code2 = (strips[numStrips].count * 4 + 3) | 0x6E028000;
        p->normal.x = PrimNormalS8.x;
        p->normal.y = PrimNormalS8.y;
        p->normal.z = PrimNormalS8.z;
        p->unknown1B = 0;
        VIColor32 *color = &p->color;
        color->r = PrimColor.r >> 1;
        color->g = PrimColor.g >> 1;
        color->b = PrimColor.b >> 1;
        color->a = PrimColor.a >> 1;
        strips[numStrips].count++;
        numQWords += 2;
        break;
    }
    case PRIMBUFFER_PACKVUNBW: {
        VIPrimVertexPackVUNBW *p = (VIPrimVertexPackVUNBW *)&data[numQWords];
        p->code = (strips[numStrips].count * 5 + 1) | 0x69028000;
        p->at = v;
        p->uv.x = PrimUV0S16.x;
        p->uv.y = PrimUV0S16.y;
        p->oneUV = (short)(1.0f / packScale.y);
        p->code2 = (strips[numStrips].count * 5 + 3) | 0x6E038000;
        p->normal.x = PrimNormalS8.x;
        p->normal.y = PrimNormalS8.y;
        p->normal.z = PrimNormalS8.z;
        p->unknown17 = 0;
        p->bones[0] = PrimBones[0] == 255 ? 0 : PrimBones[0];
        p->bones[1] = PrimBones[1] == 255 ? 0 : PrimBones[1];
        p->bones[2] = PrimBones[2] == 255 ? 0 : PrimBones[2];
        p->bones[3] = PrimBones[3] == 255 ? 0 : PrimBones[3];
        p->weights = PrimWeightsS8;
        strips[numStrips].count++;
        numQWords += 2;
        break;
    }
    case PRIMBUFFER_PACKVU: {
        VIPrimVertexPackVU *p = (VIPrimVertexPackVU *)&data[numQWords];
        p->code = (strips[numStrips].count * 2 + 1) | 0x69028000;
        p->at.x = v[0];
        p->at.y = v[1];
        p->at.z = v[2];
        p->uv.x = PrimUV0S16.x;
        p->uv.y = PrimUV0S16.y;
        p->oneUV = (short)(1.0f / packScale.y);
        strips[numStrips].count++;
        numQWords++;
        break;
    }
    default:
        return -1;
    }
    return 0;
}

int VIPrimBuffer::End()
{
    switch (type) {
    case PRIMBUFFER_VUNC:
        data[PrimVQStart].w[3] = ((strips[numStrips].count * 4 + 1) << 16) | 0x6C008000;
        data[PrimVQStart + 1].w[0] = strips[numStrips].count;
        data[PrimVQStart + 1].w[1] = 0;
        data[PrimVQStart + 1].w[2] = 0;
        data[PrimVQStart + 1].w[3] = 0;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = VIRaster::RStripOffset | 0x14000000;
        numQWords++;
        materials[numMaterials].strips++;
        numStrips++;
        break;
    case PRIMBUFFER_PACKVUNC:
        data[PrimVQStart].w[3] = 0x6C018000;
        data[PrimVQStart + 1].w[0] = strips[numStrips].count;
        data[PrimVQStart + 1].w[1] = 0;
        data[PrimVQStart + 1].w[2] = 0;
        data[PrimVQStart + 1].w[3] = 0;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = VIRaster::RStrip2Offset | 0x14000000;
        numQWords++;
        materials[numMaterials].strips++;
        numStrips++;
        break;
    case PRIMBUFFER_PACKVUNCG:
        data[PrimVQStart].w[3] = 0x6C018000;
        data[PrimVQStart + 1].w[0] = strips[numStrips].count;
        data[PrimVQStart + 1].w[1] = 0;
        data[PrimVQStart + 1].w[2] = 0;
        data[PrimVQStart + 1].w[3] = 0;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = VIRaster::RStrip3Offset | 0x14000000;
        numQWords++;
        materials[numMaterials].strips++;
        numStrips++;
        break;
    case PRIMBUFFER_PACKVUNBW:
        data[PrimVQStart].w[3] = 0x6C018000;
        data[PrimVQStart + 1].w[0] = strips[numStrips].count;
        data[PrimVQStart + 1].w[1] = 0;
        data[PrimVQStart + 1].w[2] = 0;
        data[PrimVQStart + 1].w[3] = 0;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = VIRaster::RStrip4Offset | 0x14000000;
        numQWords++;
        materials[numMaterials].strips++;
        numStrips++;
        break;
    case PRIMBUFFER_PACKVU:
        data[PrimVQStart].w[3] = 0x6C018000;
        data[PrimVQStart + 1].w[0] = strips[numStrips].count;
        data[PrimVQStart + 1].w[1] = 0;
        data[PrimVQStart + 1].w[2] = 0;
        data[PrimVQStart + 1].w[3] = 0;
        data[numQWords].w[0] = 0;
        data[numQWords].w[1] = 0;
        data[numQWords].w[2] = 0;
        data[numQWords].w[3] = VIRaster::RStrip6Offset | 0x14000000;
        numQWords++;
        materials[numMaterials].strips++;
        numStrips++;
        break;
    default:
        return -1;
    }
    return 0;
}
