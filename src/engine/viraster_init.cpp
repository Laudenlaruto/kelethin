// VIRaster::Init.
#define VIMATRIX44_CTOR
#include "vimath.h"
#include "vicontainers.h"
#include "vicolor.h"
#include "vimaterial.h"
#include "vieesurfcache.h"
#include "virastertess.h"
#include "viraster_class.h"

struct _sceDmaTag;
struct sceGsDBuffDc;

extern "C" {
int sceGsSyncV(int mode);
int sceGsSwapDBuffDc(sceGsDBuffDc *buffers, int id);
}

// PC64: registers of the PS2
#define GS_PMODE (*(volatile unsigned long *)0x12000000)
// PC64: addresses in the PS2's scratchpad
#define SPR_MODELVIEW ((VIMatrix44 *)0x70000000)
#define SPR_PROJECTION ((VIMatrix44 *)0x70000040)
#define SPR_UNKNOWN210 ((VIColor32F *)0x70000210)
#define SPR_UNKNOWN228 (*(float *)0x70000228)
#define SPR_UNKNOWN22C (*(float *)0x7000022C)

class VIPrimBuffer;
class VISurface;
class VIMaterialPal;

extern VIEESurfCache SurfCache;

int VIRaster::Init()
{
    VIMatrix44 identity;
    if (SurfCache.Init(0x230000, 0x400000) < 0)
        return -1;
    flushState = 0;
    if (InitMaterialLRU(850) < 0)
        return -1;
    if (InitDMADoubleBuffer() < 0)
        return -1;
    UploadRasterMicro(&dmaTag);
    InitGSRegisters(&dmaTag);
    identity.Identity();
    SetDefaultLights(identity);
    SetFog(1, 250.0f, 1000.0f, VIColor32F(1.0f, 1.0f, 1.0f, 1.0f));
    viewX = 0;
    viewY = 0;
    viewWidth = width;
    viewHeight = height;
    middleX = width * 0.5f;
    middleY = height * 0.5f;
    scaleX = 1.0f / middleX;
    scaleY = 1.0f / middleY;
    halfWidth = width * 0.5f;
    halfHeight = height * 0.5f;
    inverseHalfWidth = 1.0f / halfWidth;
    inverseHalfHeight = 1.0f / halfHeight;
    offsetX = 2048.0f;
    offsetY = 2048.0f;
    billboards = 0;
    overridden = 0;
    wireframe = 0;
    solidFill = 0;
    multiTexture = 1;
    time = 0;
    building = 0;
    lightsDirty = 1;
    matrixDirty = 1;
    preTranslated = 1;
    SPR_UNKNOWN210->Set(0.0f, 0.0f, 0.0f, 0.0f);
    SPR_UNKNOWN22C = 0.15f;
    SPR_UNKNOWN228 = 1.0f;
    SPR_MODELVIEW->Identity();
    SPR_PROJECTION->Identity();
    CalcClipToScreen();
    CalcMatrices();
    UploadMatrices(&dmaTag);
    if (primBuffers.Init(0) < 0)
        return -1;
    if (releasedPrimBuffers.Init() < 0)
        return -1;
    if (surfaces.Init(0) < 0)
        return -1;
    if (releasedSurfaces.Init() < 0)
        return -1;
    if (materials.Init() < 0)
        return -1;
    if (materialPals.Init(0) < 0)
        return -1;
    if (CreateDefaultResources() < 0)
        return -1;
    if (SetSolidFillMaterial() < 0)
        return -1;
    tessellate = 1;
    tess.Init();
    zBias = 0.0f;
    SetClipAndLight(1);
    Flush();
    if (!keepsPicture) {
        for (int i = 0; i < 3; i++) {
            sceGsSyncV(0);
            sceGsSwapDBuffDc(&DBuffer, frame++);
            GS_PMODE = 0x7F20;
        }
    }
    return 0;
}
