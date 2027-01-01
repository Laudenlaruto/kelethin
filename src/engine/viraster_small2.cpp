// VIRaster: strips and fans, buffers and fonts, and the state of the GS.
#include "vicontainers.h"
#include "viraster_types.h"
#include "viprimbuffer.h"
#include "virfont.h"
#include "viraster_class.h"

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

// Sixteen bytes of what goes to the graphics chip.

extern "C" {
void sceVu0CopyMatrix(void *to, const void *from);
int DisableDmac(int channel);
int RemoveDmacHandler(int channel, int id);
}
int VIEEDMASend(int channel, void *data);
extern int VIEERasterDMACHandlerID;

int VIRaster::SetOverrideMaterial()
{
    if (wireframe) {
        overridden = 0;
        if (AddMaterial(wireframeMaterial, &dmaTag) >= 0)
            FlushDMABufferIfFull();
        overridden = 1;
    } else if (solidFill) {
        overridden = 0;
        if (AddMaterial(solidFillMaterial, &dmaTag) >= 0)
            FlushDMABufferIfFull();
        overridden = 1;
    } else {
        overridden = 0;
    }
    return 0;
}

int VIRaster::Init(void *window)
{
    return Init(window, 640, 448, 0);
}

int VIRaster::BeginTriStrip()
{
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    if (lightsDirty) {
        CalcMatrices();
        UploadMatrices(&dmaTag);
    }
    building = 1;
    vertexCount = 0;
    first = (VIQWord *)(dmaTag + 1);
    vertex = (VIQWord *)(dmaTag + 3);
    return 0;
}

int VIRaster::BeginTriFan()
{
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    if (lightsDirty) {
        CalcMatrices();
        UploadMatrices(&dmaTag);
    }
    vertexCount = 0;
    first = (VIQWord *)(dmaTag + 1);
    building = 2;
    vertex = (VIQWord *)(dmaTag + 3);
    return 0;
}

int VIRaster::CreateColorBuffer(int share)
{
    VIColorBuffer *buffer = new VIColorBuffer;
    if (!buffer)
        return -1;
    int index = colorBuffers.Add(buffer);
    if (index < 0)
        return -1;
    if (share)
        buffer->users++;
    return index;
}

int VIRaster::CreateFont(int share)
{
    VIRFont *font = new VIRFont;
    if (!font)
        return -1;
    int index = fonts.Add(font);
    if (index < 0)
        return -1;
    if (share)
        font->users++;
    return index;
}

int VIRaster::Restore2D()
{
    // PC64: addresses in the PS2's scratchpad
    sceVu0CopyMatrix((void *)0x70000000, &storedModelView);
    sceVu0CopyMatrix((void *)0x70000040, &storedProjection);
    *(char *)0x70000220 = storedAmbientOn;
    *(char *)0x70000221 = storedSunOn;
    lightsDirty = 1;
    return 0;
}

int VIRaster::SetGSDithering(int on)
{
    _sceDmaTag **tag = &dmaTag;
    (*tag)->id = 0x10;
    (*tag)->next = 0;
    (*tag)->count = 3;
    VIQWord *words = (VIQWord *)*tag;
    *tag += 4;
    VIQWord *code = words + 1;
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = 0x10000000;
    code->i[3] = 0x50000000 | 2;
    VIQWord *word = words + 2;
    word->l[0] = 1UL << 60 | 0x8001;
    word->l[1] = 14;
    word = words + 3;
    word->l[0] = on;
    word->l[1] = 69;
    return 0;
}

int VIRaster::RemoveDMACHandler()
{
    if (VIEERasterDMACHandlerID != -1) {
        DisableDmac(1);
        RemoveDmacHandler(1, VIEERasterDMACHandlerID);
        VIEERasterDMACHandlerID = -1;
    }
    return 0;
}
