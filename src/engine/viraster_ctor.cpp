// VIRaster: the constructor. The classes are partial.
#define VIMATRIX44_CTOR
#include "vimath.h"
#include "vicontainers.h"
#include "vicolor.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "virastertess.h"

class VIPrimBuffer;
class VIColorBuffer;
class VISurface;
class VIRFont;
class VIMaterialPal;

struct VIVertex {
    VIVect3 position;           // 0x00
    VIVect3 normal;             // 0x0C
    VIColor32F color;           // 0x18
    VIVect2 uv;                 // 0x28
};

struct VIRasterTessNode {
    VIColor32F unknown0;
    int unknown10[2];
};

VIRaster::VIRaster()
{
    spr = 0;
    flushes = 1;
    microcode = MICRO_NONE;
    spr0 = 0;
    spr1 = 0;
    vertex = 0;
    first = 0;
    packets = 0;
    dmaBuffers[0] = 0;
    dmaBuffers[1] = 0;
    dmaTag = 0;
    dmaStart = 0;
    material = -1;
    solidFillMaterial = -1;
    solidFillUIMaterial = -1;
    solidFillUIAVGMaterial = -1;
    wireframeMaterial = -1;
    portalMaterial = -1;
    blitMaterial = -1;
}
