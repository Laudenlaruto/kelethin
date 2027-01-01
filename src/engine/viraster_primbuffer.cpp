// VIRaster: drawing a buffer of triangles: one packet for each of its materials, and the vertices by reference.
#include "../ptrint.h"
#include "vicontainers.h"
#include "vimath.h"
#include "viraster_types.h"
#include "vimaterial.h"
#include "viprimbuffer.h"
#define VIRASTER_INLINE_DEPTHSORT
#include "viraster.h"

#define DMA_REF 0x30
#define DMA_CALL 0x50

// in the scratchpad
// PC64: addresses in the PS2's scratchpad
#define SPR_MODELVIEW (*(VIMatrix44 *)0x70000100)
#define SPR_LOCALLIGHT (*(VIVect3 *)0x70000190)     // where the point light is for the buffer
#define SPR_LIGHTRADIUS (*(float *)0x700001CC)
#define SPR_PACKSCALE (*(VIVect4 *)0x70000210)      // what the packed numbers are multiplied with
#define SPR_POINTLIGHTS (*(unsigned char *)0x70000222)
#define SPR_BLEND (*(float *)0x70000228)

extern "C" void FlushCache(int operation);
int VIEEDMASync(int channel);
void VIEEDMASend(int channel, void *tag);

// The material behind a number of a palette.
VIMaterial *VIRaster::GetMaterialPalEntry(int palette, ptrint i)
{
    i = materialPals[palette]->materials[(int)i];
    return (VIMaterial *)i;
}

static inline void AddTag(_sceDmaTag *&tag, int id, int count, void *data)
{
    tag->id = id;
    tag->next = (_sceDmaTag *)data;
    tag->count = count;
    tag++;
}

int VIRaster::DrawPrimBuffer(int index, int palette, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    switch (buffer->type) {
    case 0:
        return DrawPrimBufferVUNC(index, palette, flags);
    case 2:
        return DrawPrimBufferPackVUNC(index, palette, flags);
    case 4:
        return DrawPrimBufferPackVUNCG(index, palette, flags);
    case 5:
        return DrawPrimBufferPackVUNBW(index, palette, flags);
    case 8:
        return DrawPrimBufferPackVU(index, palette, 1.0f, flags);
    }
    return -1;
}

int VIRaster::Flush()
{
    if (dmaTag != dmaStart) {
        _sceDmaTag **tag = &dmaTag;
        (*tag)->id = 0x70;
        (*tag)->next = 0;
        (*tag)->count = 0;
        (*tag)++;
        FlushCache(0);
        VIEEDMASync(1);
        VIEEDMASend(1, dmaStart);
        if (dmaStart == dmaBuffers[0])
            dmaStart = dmaTag = dmaBuffers[1];
        else
            dmaStart = dmaTag = dmaBuffers[0];
        materialCount = 0;
        flushes++;
    }
    return 0;
}

int VIRaster::FlushDMABufferIfFull()
{
    if (dmaTag != dmaStart && (dmaTag - dmaStart > 0x9200 || materialCount > 820)) {
        if (!flushState) {
            VIEEDMASync(1);
            Flip();
            frame--;
        }
        flushState = 1;
        Flush();
    }
    return 0;
}

int VIRaster::DrawPrimBufferVUNC(int index, int palette, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    int sorted = 0;
    FlushDMABufferIfFull();
    if (lightsDirty) {
        CalcMatrices();
        UploadMatrices(&dmaTag);
    }
    for (int i = 0; i < buffer->numMaterials; i++) {
        ptrint material = (ptrint)GetMaterialPalEntry(palette, buffer->materials[i].material);
        int opaque = MaterialHasDepthSort(material);
        if (!opaque)
            sorted = 1;
        if (opaque ? flags & 1 : flags & 2) {
            AddMaterial(material, &dmaTag);
            AddTag(dmaTag, DMA_REF, buffer->materials[i].size, buffer->data + buffer->materials[i].start);
        }
    }
    FlushDMABufferIfFull();
    return sorted;
}

int VIRaster::DrawPrimBufferPackVUNC(int index, int palette, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    int sorted = 0;
    FlushDMABufferIfFull();
    SPR_PACKSCALE = buffer->packScale;
    if (lightsDirty)
        CalcMatrices();
    pointLit = 0;
    if (SPR_POINTLIGHTS) {
        VISphere light;
        light.r = SPR_LIGHTRADIUS * (1.0f / sqrtf(SPR_MODELVIEW.row[0][0] * SPR_MODELVIEW.row[0][0] + SPR_MODELVIEW.row[0][1] * SPR_MODELVIEW.row[0][1] + SPR_MODELVIEW.row[0][2] * SPR_MODELVIEW.row[0][2]));
        light.c = SPR_LOCALLIGHT;
        if (buffer->box.Intersects(light))
            pointLit = 1;
    }
    UploadMatrices(&dmaTag);
    for (int i = 0; i < buffer->numMaterials; i++) {
        ptrint material = (ptrint)GetMaterialPalEntry(palette, buffer->materials[i].material);
        int opaque = MaterialHasDepthSort(material);
        if (!opaque)
            sorted = 1;
        if (opaque ? flags & 1 : flags & 2) {
            AddMaterial(material, &dmaTag);
            AddTag(dmaTag, DMA_REF, buffer->materials[i].size, buffer->data + buffer->materials[i].start);
        }
    }
    FlushDMABufferIfFull();
    return sorted;
}

int VIRaster::DrawPrimBufferPackVUNCG(int index, int palette, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    int sorted = 0;
    FlushDMABufferIfFull();
    SPR_PACKSCALE = buffer->packScale;
    if (lightsDirty)
        CalcMatrices();
    UploadMatrices(&dmaTag);
    if (preTranslated)
        UploadPreTrans(&dmaTag);
    for (int i = 0; i < buffer->numMaterials; i++) {
        ptrint material = (ptrint)GetMaterialPalEntry(palette, buffer->materials[i].material);
        int opaque = MaterialHasDepthSort(material);
        if (!opaque)
            sorted = 1;
        if (opaque ? flags & 1 : flags & 2) {
            AddMaterial(material, &dmaTag);
            AddTag(dmaTag, DMA_REF, buffer->materials[i].size, buffer->data + buffer->materials[i].start);
        }
    }
    FlushDMABufferIfFull();
    if (DrawPrimBufferTessPackVUNCG(index, palette, flags))
        sorted = 1;
    return sorted;
}

int VIRaster::DrawPrimBufferPackVUNBW(int index, int palette, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    int sorted = 0;
    FlushDMABufferIfFull();
    SPR_PACKSCALE = buffer->packScale;
    if (lightsDirty)
        CalcMatrices();
    UploadMatrices(&dmaTag);
    for (int i = 0; i < buffer->numMaterials; i++) {
        ptrint material = (ptrint)GetMaterialPalEntry(palette, buffer->materials[i].material);
        int opaque = MaterialHasDepthSort(material);
        if (!opaque)
            sorted = 1;
        if (opaque ? flags & 1 : flags & 2) {
            AddMaterial(material, &dmaTag);
            AddTag(dmaTag, DMA_REF, buffer->materials[i].size, buffer->data + buffer->materials[i].start);
        }
    }
    FlushDMABufferIfFull();
    return sorted;
}

int VIRaster::DrawPrimBufferPackVU(int index, int palette, float blend, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    int sorted = 0;
    FlushDMABufferIfFull();
    SPR_BLEND = blend;
    SPR_PACKSCALE = buffer->packScale;
    if (lightsDirty)
        CalcMatrices();
    UploadMatrices(&dmaTag);
    for (int i = 0; i < buffer->numMaterials; i++) {
        ptrint material = (ptrint)GetMaterialPalEntry(palette, buffer->materials[i].material);
        int opaque = MaterialHasDepthSort(material);
        if (!opaque)
            sorted = 1;
        if (opaque ? flags & 1 : flags & 2) {
            AddMaterial(material, &dmaTag);
            AddTag(dmaTag, DMA_REF, buffer->materials[i].size, buffer->data + buffer->materials[i].start);
        }
    }
    FlushDMABufferIfFull();
    return sorted;
}

int VIRaster::DrawPrimBufferPackVUNC(int index, int colors, int palette, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    VIColorBuffer *tint = colorBuffers[colors];
    int sorted = 0;
    FlushDMABufferIfFull();
    if (index != tint->primBuffer)
        return -1;
    SPR_PACKSCALE = buffer->packScale;
    if (lightsDirty)
        CalcMatrices();
    pointLit = 0;
    if (SPR_POINTLIGHTS) {
        VISphere light;
        light.r = SPR_LIGHTRADIUS * (1.0f / sqrtf(SPR_MODELVIEW.row[0][0] * SPR_MODELVIEW.row[0][0] + SPR_MODELVIEW.row[0][1] * SPR_MODELVIEW.row[0][1] + SPR_MODELVIEW.row[0][2] * SPR_MODELVIEW.row[0][2]));
        light.c = SPR_LOCALLIGHT;
        if (buffer->box.Intersects(light))
            pointLit = 1;
    }
    UploadMatrices(&dmaTag);
    for (int i = 0; i < tint->numMaterials; i++) {
        ptrint material = (ptrint)GetMaterialPalEntry(palette, tint->materials[i].material);
        int opaque = MaterialHasDepthSort(material);
        if (!opaque)
            sorted = 1;
        if (opaque ? flags & 1 : flags & 2) {
            AddMaterial(material, &dmaTag);
            AddTag(dmaTag, DMA_CALL, 0, tint->tags + tint->materials[i].start);
        }
    }
    FlushDMABufferIfFull();
    return sorted;
}
int VIRaster::DrawPrimBuffer(int index, int colors, int palette, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    switch (buffer->type) {
    case 2:
        return DrawPrimBufferPackVUNC(index, colors, palette, flags);
    case 0:
    case 4:
    case 5:
        return -1;
    }
    return -1;
}
