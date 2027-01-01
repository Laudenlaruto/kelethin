// VIMaterial: what the graphics chip gets for a layer. Each step of `to` is written where it stands in retail: inside the arms of a
// choice, whose equal ends the compiler joins. The classes are partial.
#include "vimath.h"
#include "vicolor.h"
#include "viraster_types.h"
#include "vimaterial.h"
#include "viraster_class.h"

// Sixteen bytes of what goes to the graphics chip.

struct VIZBuffer {              // the register ZBUF
    unsigned long base : 9;
    unsigned long pad9 : 15;
    unsigned long format : 4;
    unsigned long pad28 : 4;
    unsigned long mask : 1;
    unsigned long pad33 : 31;
};

// a value for a register, and the register's number
#define PUT(value, number) \
    to->l[0] = value; \
    to->l[1] = number; \
    to++
#define LONG(x) ((unsigned long)(x))
// the tag in front of data, and three registers of the chip
#define TAG(loops, end, pre, prim, format, registers) \
    (LONG(loops) | LONG(end) << 15 | LONG(pre) << 46 | LONG(prim) << 47 | LONG(format) << 58 | LONG(registers) << 60)
#define PRIM(kind, shaded, textured, fogged, blended) \
    (LONG(kind) | LONG(shaded) << 3 | LONG(textured) << 4 | LONG(fogged) << 5 | LONG(blended) << 6)
#define CLAMP(x, y) (LONG(x) | LONG(y) << 2)
#define ZBUF(base, format, mask) (LONG(base) | LONG(format) << 24 | LONG(mask) << 32)

// The packet that sends the material to the vector unit: its length in quadwords.
int VIMaterial::ConstructDMAPacket(VIRaster &raster, VIQWord *to)
{
    VIColor32F color;
    int passes = 1;
    if (raster.multiTexture)
        passes = layerCount;
    if (flags & 4)
        Process(raster.GetTime());
    to->i[0] = 0;
    to->i[1] = 0;
    to->i[2] = 0x10000000;
    to->i[3] = (passes * 17 + 1) << 16 | 0x6C0001B3;
    to++;
    to->i[0] = passes;
    to->i[1] = 0;
    to->i[2] = 0;
    to->i[3] = 0;
    to++;
    int size = 2;
    for (int i = 0; i < passes; i++) {
        if (layers[i].flags & 0x20)
            ConstructWirePass(i, raster, to);
        else if (layers[i].texture != -1)
            ConstructTextPass(i, raster, to);
        else
            ConstructSolidFillPass(i, raster, to);
        to += 17;
        size += 17;
    }
    dirty = 0;
    return size;
}

// With a texture.
int VIMaterial::ConstructTextPass(int pass, VIRaster &raster, VIQWord *to)
{
    VIColor32F color;
    if (!(layers[pass].flags & 6)) {
        to->i[0] = 1;
        to->i[1] = 0;
        to->i[2] = 0;
        to->i[3] = 0;
        to++;
    } else {
        to->i[0] = 3;
        to->i[1] = 0;
        to->i[2] = 0;
        to->i[3] = 0;
        to++;
    }
    PUT(0x1000000000008008, 14);
    if (layers[pass].blendMode) {
        PUT(flags & 1 ? 0x53001 : 0x33001, 0x47);
    } else {
        PUT(flags & 1 ? 0x5080B : 0x3080B, 0x47);
    }
    switch (layers[pass].blendMode) {
    case 1:
        PUT(0x8000000048, 0x42);
        break;
    case 2:
        PUT(0x8000000042, 0x42);
        break;
    case 3:
        PUT(0x8000000044, 0x42);
        break;
    case 4:
        PUT(0x8000000089, 0x42);
        break;
    case 0:
    default:
        PUT(0x8000000064, 0x42);
        break;
    }
    unsigned long clampU = layers[pass].flags & 2 ? 1 : 0;
    unsigned long clamp;
    if (layers[pass].flags & 4)
        clamp = CLAMP(clampU, 1);
    else
        clamp = CLAMP(clampU, 0);
    PUT(clamp, 8);
    to->l[0] = layers[pass].registers[VIMaterialPass::TEX0].l[0];
    to->l[1] = layers[pass].registers[VIMaterialPass::TEX0].l[1];
    to++;
    to->l[0] = layers[pass].registers[VIMaterialPass::TEX1].l[0];
    to->l[1] = layers[pass].registers[VIMaterialPass::TEX1].l[1];
    to++;
    to->l[0] = layers[pass].registers[VIMaterialPass::MIPTBP1].l[0];
    to->l[1] = layers[pass].registers[VIMaterialPass::MIPTBP1].l[1];
    to++;
    to->l[0] = layers[pass].registers[VIMaterialPass::MIPTBP2].l[0];
    to->l[1] = layers[pass].registers[VIMaterialPass::MIPTBP2].l[1];
    to++;
    VIZBuffer z;
    *(long *)&z = raster.GetZBufferReg();
    PUT(ZBUF(z.base, z.format, flags & 2 ? 0 : 1), 0x4E);
    long fogged = raster.fogMode && layers[pass].blendMode != 4 ? 1 : 0;
    long blended = layers[pass].blendMode ? 1 : 0;
    PUT(TAG(3, 1, 1, (28 | fogged << 5 | blended << 6), 0, 3), 0x412);
    PUT(TAG(3, 1, 1, (29 | fogged << 5 | blended << 6), 0, 3), 0x412);
    PUT(TAG(3, 1, 1, (10 | fogged << 5 | blended << 6), 0, 2), 0x41);
    color = layers[pass].color;
    color *= 128.0f;
    if (layers[pass].blendMode)
        color[3] *= 0.5f;
    to->f[0] = color[0];
    to->f[1] = color[1];
    to->f[2] = color[2];
    to->f[3] = color[3];
    to++;
    to->f[0] = layers[pass].matrix.row[0][0];
    to->f[1] = layers[pass].matrix.row[0][1];
    to->f[2] = layers[pass].matrix.row[0][2];
    to++;
    to->f[0] = layers[pass].matrix.row[1][0];
    to->f[1] = layers[pass].matrix.row[1][1];
    to->f[2] = layers[pass].matrix.row[1][2];
    to++;
    to->f[0] = layers[pass].matrix.row[2][0] + layers[pass].uvOffset[0];
    to->f[1] = layers[pass].matrix.row[2][1] + layers[pass].uvOffset[1];
    to->f[2] = layers[pass].matrix.row[2][2];
    return 0;
}

// Without a texture: the places of its registers stay empty.
int VIMaterial::ConstructSolidFillPass(int pass, VIRaster &raster, VIQWord *to)
{
    VIColor32F color;
    to->i[0] = 0;
    to->i[1] = 0;
    to->i[2] = 0;
    to->i[3] = 0;
    to++;
    PUT(0x1000000000008003, 14);
    PUT(flags & 1 ? 0x50000 : 0x30000, 0x47);
    switch (layers[pass].blendMode) {
    case 1:
        PUT(0x8000000048, 0x42);
        break;
    case 2:
        PUT(0x8000000042, 0x42);
        break;
    case 3:
        PUT(0x8000000044, 0x42);
        break;
    case 4:
        PUT(0x8000000089, 0x42);
        break;
    case 0:
    default:
        PUT(0x8000000064, 0x42);
        break;
    }
    VIZBuffer z;
    *(long *)&z = raster.GetZBufferReg();
    PUT(ZBUF(z.base, z.format, flags & 2 ? 0 : 1), 0x4E);
    to += 5;
    PUT(layers[pass].blendMode ? TAG(3, 1, 1, PRIM(4, 1, 0, 0, 1), 0, 2) : TAG(3, 1, 1, PRIM(4, 1, 0, 0, 0), 0, 2), 0x41);
    PUT(layers[pass].blendMode ? TAG(3, 1, 1, PRIM(5, 1, 0, 0, 1), 0, 2) : TAG(3, 1, 1, PRIM(5, 1, 0, 0, 0), 0, 2), 0x41);
    PUT(layers[pass].blendMode ? TAG(3, 1, 1, PRIM(2, 1, 0, 0, 1), 0, 2) : TAG(3, 1, 1, PRIM(2, 1, 0, 0, 0), 0, 2), 0x41);
    color = layers[pass].color;
    color *= 255.0f;
    if (layers[pass].blendMode)
        color[3] *= 0.5f;
    to->f[0] = color[0];
    to->f[1] = color[1];
    to->f[2] = color[2];
    to->f[3] = color[3];
    return 0;
}

// Lines only.
int VIMaterial::ConstructWirePass(int pass, VIRaster &raster, VIQWord *to)
{
    VIColor32F color;
    to->i[0] = 2;
    to->i[1] = 0;
    to->i[2] = 0;
    to->i[3] = 0;
    to++;
    PUT(0x1000000000008002, 14);
    PUT(0x50000, 0x47);
    PUT(0x8000000064, 0x42);
    to += 6;
    PUT(TAG(3, 1, 1, PRIM(4, 1, 0, 0, 0), 0, 2), 0x41);
    PUT(TAG(3, 1, 1, PRIM(5, 1, 0, 0, 0), 0, 2), 0x41);
    PUT(TAG(3, 1, 1, PRIM(2, 1, 0, 0, 0), 0, 2), 0x41);
    color = layers[pass].color;
    color *= 128.0f;
    to->f[0] = color[0];
    to->f[1] = color[1];
    to->f[2] = color[2];
    to->f[3] = color[3];
    return 0;
}
