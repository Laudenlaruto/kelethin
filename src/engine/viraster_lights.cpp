// VIRaster: lights, matrices and the colour of the empty screen.
#include "vimath.h"
#include "vicontainers.h"
#include "vicolor.h"
#include "viraster_types.h"
#include "viraster_class.h"
#include "viprimbuffer.h"
#include "gsdbuffer.h"
#include "vipicksegment.h"

class VIPrimBuffer;
class VIColorBuffer;
class VIMaterialPal;

extern "C" {
void FlushCache(int operation);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
void sceVu0CopyMatrix(void *to, const void *from);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, unsigned short timeout);
void sceGsSwapDBuffDc(sceGsDBuffDc *buffers, int frame);
}
extern char VIDMARasterMicrocode[];
extern char VIDMABillboardMicrocode[];

// Sixteen bytes of what goes to the graphics chip.

// In the scratchpad.
// PC64: addresses in the PS2's scratchpad
#define SPR_MODELVIEW ((VIMatrix44 *)0x70000000)
#define SPR_PROJECTION ((VIMatrix44 *)0x70000040)
#define SPR_MODELVIEW_PROJECTION ((VIMatrix44 *)0x70000080)
#define SPR_CLIP_TO_SCREEN ((VIMatrix44 *)0x700000C0)
#define SPR_VIEW_TO_MODEL ((VIMatrix44 *)0x70000100)
#define SPR_MODEL_TO_SCREEN ((VIMatrix44 *)0x70000140)
#define SPR_MODEL_SUN ((VIVect3 *)0x70000180)
#define SPR_MODEL_POINT_LIGHT ((VIVect3 *)0x70000190)
#define SPR_SUN ((VIRasterDirLight *)0x700001A0)
#define SPR_DIR_LIGHTS ((VIRasterDirLight *)0x700001BC)
#define SPR_POINT_LIGHTS ((VIRasterPointLight *)0x700001C0)
#define SPR_FLOAT(offset) (*(float *)(0x70000000 + (offset)))
#define SPR_AMBIENT(i) SPR_FLOAT(0x1E0 + 4 * (i))
#define SPR_FOG(i) SPR_FLOAT(0x1F0 + 4 * (i))
#define SPR_STATIC_LIGHTING(i) SPR_FLOAT(0x200 + 4 * (i))
#define SPR_BIAS(i) SPR_FLOAT(0x210 + 4 * (i))
#define SPR_AMBIENT_ON ((unsigned char *)0x70000220)
#define SPR_SUN_ON ((unsigned char *)0x70000221)
#define SPR_POINT_LIGHT_ON ((unsigned char *)0x70000222)
#define SPR_MATERIAL_COLOR ((VIColor32 *)0x70000224)
#define SPR_BLEND(i) SPR_FLOAT(0x228 + 4 * (i))

int VIRaster::SetSunLight(const VIMatrix44 &matrix, const VIRasterDirLight &light)
{
    SPR_SUN->direction = light.direction;
    SPR_SUN->color = light.color;
    matrix.SubMatrixMul(light.direction, SPR_SUN->direction);
    SPR_SUN->direction.Normalize();
    lightsDirty = 1;
    return 0;
}

int VIRaster::SetDirLight(int index, const VIMatrix44 &matrix, const VIRasterDirLight &light)
{
    SPR_DIR_LIGHTS[index].direction = light.direction;
    SPR_DIR_LIGHTS[index].color = light.color;
    matrix.SubMatrixMul(light.direction, SPR_DIR_LIGHTS[index].direction);
    SPR_DIR_LIGHTS[index].direction.Normalize();
    lightsDirty = 1;
    return 0;
}

int VIRaster::SetPointLight(int index, const VIMatrix44 &matrix, const VIRasterPointLight &light)
{
    SPR_POINT_LIGHTS[index].location = light.location;
    SPR_POINT_LIGHTS[index].range = light.range;
    SPR_POINT_LIGHTS[index].color = light.color;
    matrix.Mul(light.location, SPR_POINT_LIGHTS[index].location);
    lightsDirty = 1;
    return 0;
}

int VIRaster::SetDefaultLights(const VIMatrix44 &matrix)
{
    VIVect3 sun;
    VIVect3 unused;
    ((VIColor32F *)&SPR_AMBIENT(0))->Set(0.4f, 0.4f, 0.4f, 0.0f);
    *SPR_AMBIENT_ON = 1;
    sun.Set(-0.577f, -0.577f, -0.577f);
    unused.Set(0.577f, 0.577f, 0.577f);
    matrix.SubMatrixMul(sun, SPR_SUN->direction);
    SPR_SUN->direction.Normalize();
    SPR_SUN->color.Set(0.8f, 0.8f, 0.8f, 0.0f);
    *SPR_SUN_ON = 1;
    ((VIColor32F *)&SPR_STATIC_LIGHTING(0))->Set(0.0f, 0.0f, 0.0f, 1.0f);
    lightsDirty = 1;
    return 0;
}

int VIRaster::CalcMatrices()
{
    SPR_MODELVIEW_PROJECTION->Mul(*SPR_MODELVIEW, *SPR_PROJECTION);
    SPR_MODEL_TO_SCREEN->Mul(*SPR_MODELVIEW_PROJECTION, *SPR_CLIP_TO_SCREEN);
    SPR_VIEW_TO_MODEL->InvertAffine(*SPR_MODELVIEW);
    SPR_VIEW_TO_MODEL->SubMatrixMul(SPR_SUN->direction, *SPR_MODEL_SUN);
    SPR_MODEL_SUN->Normalize();
    if (*SPR_POINT_LIGHT_ON)
        SPR_VIEW_TO_MODEL->Mul(SPR_POINT_LIGHTS[0].location, *SPR_MODEL_POINT_LIGHT);
    return 0;
}

int VIRaster::SetClearColor(const VIColor32F &color)
{
    VIColor32 c;
    clearColor = color;
    c.Set(clearColor);
    long rgbaq = (unsigned long)c.r | (unsigned long)c.g << 8 | (unsigned long)c.b << 16 | (unsigned long)c.a << 24 | (unsigned long)0x3F800000 << 32;
    long &first = DBuffer.clear0.color;
    long &second = DBuffer.clear1.color;
    first = rgbaq;
    second = rgbaq;
    FlushCache(0);
    return 0;
}

int VIRaster::SetFogRegisters()
{
    VIColor32 c;
    _sceDmaTag **tag = &dmaTag;
    (*tag)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = 3;
    VIQWord *code = (VIQWord *)*tag + 1;
    *tag += 4;
    c.Set(fogColor);
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = 0x10000000;
    code->i[3] = 0x50000000 | 2;
    VIQWord *word = code + 1;
    word->l[0] = 1UL << 60 | 0x8001;
    word->l[1] = 14;
    word = code + 2;
    word->l[0] = c.r | (unsigned long)c.g << 8 | (unsigned long)c.b << 16;
    word->l[1] = 61;
    return 0;
}

int VIRaster::SetGSScissoring()
{
    VIVect2I min;
    VIVect2I max;
    min[0] = viewX;
    min[1] = viewY;
    max[0] = viewX + viewWidth - 1;
    max[1] = viewY + viewHeight - 1;
    _sceDmaTag **tag = &dmaTag;
    (*tag)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = 4;
    VIQWord *words = (VIQWord *)*tag;
    *tag += 5;
    VIQWord *code = words + 1;
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = 0x10000000;
    code->i[3] = 0x50000000 | 3;
    VIQWord *word = words + 2;
    word->l[0] = 1UL << 60 | 0x8002;
    word->l[1] = 14;
    word = words + 3;
    word->l[0] = (unsigned long)min[0] | (unsigned long)max[0] << 16 | (unsigned long)min[1] << 32 | (unsigned long)max[1] << 48;
    word->l[1] = 64;
    word = words + 4;
    word->l[0] = (unsigned long)min[0] | (unsigned long)max[0] << 16 | (unsigned long)min[1] << 32 | (unsigned long)max[1] << 48;
    word->l[1] = 65;
    return 0;
}

int VIRaster::InitGSRegisters(_sceDmaTag **tag)
{
    (*tag)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = 5;
    VIQWord *words = (VIQWord *)*tag;
    *tag += 6;
    VIQWord *code = words + 1;
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = 0x10000000;
    code->i[3] = 0x50000000 | 4;
    VIQWord *word = words + 2;
    word->l[0] = 1UL << 60 | 0x8003;
    word->l[1] = 14;
    word = words + 3;
    word->l[0] = 1;
    word->l[1] = 70;
    word = words + 4;
    word->l[0] = 0x30000;
    word->l[1] = 71;
    word = words + 5;
    word->l[0] = 0x6071243571603524UL;
    word->l[1] = 68;
    ditherMatrix = 1;
    return 0;
}

int VIRaster::SetGSDitherMatrix(int kind, _sceDmaTag **tag)
{
    if (ditherMatrix != kind) {
        (*tag)->id = 16;
        (*tag)->next = 0;
        (*tag)->count = 3;
        VIQWord *words = (VIQWord *)*tag;
        *tag += 4;
        VIQWord *word = words + 1;
        word->i[0] = 0;
        word->i[1] = 0;
        word->i[2] = 0x10000000;
        word->i[3] = 0x50000000 | 2;
        word = words + 2;
        word->l[0] = 1UL << 60 | 0x8001;
        word->l[1] = 14;
        word = words + 3;
        if (kind == 1)
            word->l[0] = 0x6071243571603524UL;
        else
            word->l[0] = 0x2031312020313120UL;
        word->l[1] = 68;
        ditherMatrix = kind;
    }
    return 0;
}

// Room for some words, with their tag before them.
inline VIQWord *BeginPacket(_sceDmaTag **tag, int count)
{
    (*tag)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = count;
    VIQWord *data = (VIQWord *)*tag + 1;
    *tag += count + 1;
    return data;
}

int VIRaster::UploadRasterMicro(_sceDmaTag **tag)
{
    VIQWord *code = BeginPacket(tag, 1);
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = 0;
    code->i[3] = 0x13000000;
    (*tag)->id = 80;
    (*tag)->next = (_sceDmaTag *)VIDMARasterMicrocode;
    (*tag)->count = 0;
    *tag += 1;
    code = BeginPacket(tag, 1);
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = PrimBuffer1 | 0x03000000;
    code->i[3] = (PrimBuffer2 - PrimBuffer1) | 0x02000000;
    microcode = MICRO_RASTER;
    lightsDirty = 1;
    preTranslated = 1;
    return 0;
}

int VIRaster::UploadBillboardMicro(_sceDmaTag **tag)
{
    VIQWord *code = BeginPacket(tag, 1);
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = 0;
    code->i[3] = 0x13000000;
    (*tag)->id = 80;
    (*tag)->next = (_sceDmaTag *)VIDMABillboardMicrocode;
    (*tag)->count = 0;
    *tag += 1;
    code = BeginPacket(tag, 1);
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = 0x0300021A;
    code->i[3] = 0x020000F0;
    microcode = MICRO_BILLBOARD;
    matrixDirty = 1;
    return 0;
}

int VIRaster::UploadPerMaterial(_sceDmaTag **tag)
{
    VIColor32F color;
    color.r = SPR_MATERIAL_COLOR->r * (1.0f / 255.0f);
    color.g = SPR_MATERIAL_COLOR->g * (1.0f / 255.0f);
    color.b = SPR_MATERIAL_COLOR->b * (1.0f / 255.0f);
    color.a = SPR_MATERIAL_COLOR->a * (1.0f / 255.0f);
    (*tag)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = 3;
    VIQWord *words = (VIQWord *)*tag;
    *tag += 4;
    VIQWord *code = words + 1;
    code->i[0] = 0;
    code->i[1] = 0;
    code->i[2] = 0;
    code->i[3] = (ColorMatrix + 2) | 0x6C010000;
    VIQWord *word = words + 2;
    word->f[0] = color.r + SPR_AMBIENT(0);
    word->f[1] = color.g + SPR_AMBIENT(1);
    word->f[2] = color.b + SPR_AMBIENT(2);
    word->f[3] = color.a + SPR_AMBIENT(3);
    word = words + 3;
    word->i[0] = 0;
    word->i[1] = 0;
    word->i[2] = 0;
    word->i[3] = RMaterialOffset | 0x14000000;
    return 0;
}

int VIRaster::UploadMatrices(_sceDmaTag **tag)
{
    VIQWord *word = (VIQWord *)*tag;
    ((_sceDmaTag *)word)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = 23;
    VIQWord *words = (VIQWord *)*tag;
    *tag += 24;
    word = words + 1;
    word->i[0] = 0;
    word->i[1] = 0;
    word->i[2] = 0x13000000;
    word->i[3] = 0x6C150000;
    sceVu0CopyMatrix(words + 2, SPR_MODEL_TO_SCREEN);
    sceVu0CopyMatrix(words + 6, SPR_MODELVIEW_PROJECTION);
    sceVu0CopyMatrix(words + 10, SPR_CLIP_TO_SCREEN);
    word = words + 14;
    word->f[0] = SPR_FLOAT(0x180);
    word->f[1] = -SPR_FLOAT(0x188);
    word->f[2] = SPR_FLOAT(0x184);
    word->f[3] = 0.0f;
    word = words + 15;
    word->f[0] = SPR_FLOAT(0x190);
    word->f[1] = SPR_FLOAT(0x194);
    word->f[2] = SPR_FLOAT(0x198);
    word->f[3] = *SPR_POINT_LIGHT_ON ? 1.0f / SPR_FLOAT(0x1CC) : 1.0f;
    word = words + 16;
    word->i[0] = pointLit;
    word->f[1] = SPR_BLEND(1);
    word->f[2] = 0.0f;
    word->f[3] = SPR_BLEND(0);
    word = words + 17;
    if (*SPR_SUN_ON) {
        word->f[0] = SPR_FLOAT(0x1AC);
        word->f[1] = SPR_FLOAT(0x1B0);
        word->f[2] = SPR_FLOAT(0x1B4);
        word->f[3] = SPR_FLOAT(0x1B8);
    } else {
        word->f[0] = 0.0f;
        word->f[1] = 0.0f;
        word->f[2] = 0.0f;
        word->f[3] = 0.0f;
    }
    word++;
    if (*SPR_POINT_LIGHT_ON) {
        const VIRasterPointLight &light = SPR_POINT_LIGHTS[0];
        word->f[0] = light.color.r;
        word->f[1] = light.color.g;
        word->f[2] = light.color.b;
        word->f[3] = 0.0f;
    } else {
        word->f[0] = 0.0f;
        word->f[1] = 0.0f;
        word->f[2] = 0.0f;
        word->f[3] = 0.0f;
    }
    word++;
    if (*SPR_AMBIENT_ON) {
        word->f[0] = SPR_AMBIENT(0);
        word->f[1] = SPR_AMBIENT(1);
        word->f[2] = SPR_AMBIENT(2);
        word->f[3] = SPR_AMBIENT(3);
    } else {
        word->f[0] = 0.0f;
        word->f[1] = 0.0f;
        word->f[2] = 0.0f;
        word->f[3] = 0.0f;
    }
    word++;
    word->f[0] = SPR_BIAS(0);
    word->f[1] = SPR_BIAS(1);
    word->f[2] = SPR_BIAS(2);
    word->f[3] = SPR_BIAS(3);
    word++;
    word->f[0] = SPR_FOG(0);
    word->f[1] = SPR_FOG(1);
    word->f[2] = SPR_FOG(2);
    word->f[3] = SPR_FOG(3);
    word++;
    word->f[0] = SPR_STATIC_LIGHTING(0);
    word->f[1] = SPR_STATIC_LIGHTING(1);
    word->f[2] = SPR_STATIC_LIGHTING(2);
    word->f[3] = SPR_STATIC_LIGHTING(3);
    word++;
    word->i[0] = 0;
    word->i[1] = 0;
    word->i[2] = 0;
    word->i[3] = RInitOffset | 0x14000000;
    lightsDirty = 0;
    SPR_MATERIAL_COLOR->r = 0;
    SPR_MATERIAL_COLOR->g = 0;
    SPR_MATERIAL_COLOR->b = 0;
    SPR_MATERIAL_COLOR->a = 0;
    return 0;
}

int VIRaster::BlitBegin(_sceDmaTag **tag)
{
    if (lightsDirty) {
        CalcMatrices();
        UploadMatrices(tag);
    }
    first = (VIQWord *)*tag + 1;
    vertexCount = 0;
    building = 2;
    vertex = (VIQWord *)*tag + 3;
    return 0;
}

int VIRaster::BlitEnd(_sceDmaTag **tag)
{
    vertex->i[0] = 0;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = RFanOffset | 0x14000000;
    vertex++;
    int count = vertex - first;
    vertex = first;
    vertex->i[0] = 0;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = (count - 2) << 16 | 0x6C008000;
    vertex++;
    vertex->i[0] = vertexCount;
    vertex->i[1] = 0;
    vertex->i[2] = 0;
    vertex->i[3] = 0;
    vertex++;
    (*tag)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = count;
    *tag += count + 1;
    building = 0;
    return 0;
}

int VIRaster::PickPrimBuffer(VIPickSegment &segment, int buffer, int pal)
{
    int hit = 0;
    VIPickSegment inModel;
    SPR_VIEW_TO_MODEL->Invert(*SPR_MODELVIEW);
    if (inModel.Init(segment, *SPR_VIEW_TO_MODEL) < 0)
        return -1;
    VIMaterialPal *materials = materialPals[pal];
    VIPrimBuffer *primitives = PrimBuffer(buffer);
    if (!Cull(inModel, primitives->box)) {
        switch (PrimBuffer(buffer)->type) {
        case 0:
            hit = PickPrimBufferVUNC(inModel, *primitives, *materials);
            if (hit) {
                if (segment.Init(inModel, *SPR_MODELVIEW) < 0)
                    return -1;
                hit = 1;
            }
            break;
        case 2:
            hit = PickPrimBufferPackVUNC(inModel, *primitives, *materials);
            if (hit) {
                if (segment.Init(inModel, *SPR_MODELVIEW) < 0)
                    return -1;
                hit = 1;
            }
            break;
        case 4:
            hit = PickPrimBufferPackVUNCG(inModel, *primitives, *materials);
            if (hit) {
                if (segment.Init(inModel, *SPR_MODELVIEW) < 0)
                    return -1;
                hit = 1;
            }
            break;
        case 5:
            hit = PickPrimBufferPackVUNBW(inModel, *primitives, *materials);
            if (hit) {
                if (segment.Init(inModel, *SPR_MODELVIEW) < 0)
                    return -1;
                hit = 1;
            }
            break;
        }
    }
    if (hit) {
        segment.hitColor[0] += SPR_STATIC_LIGHTING(0);
        segment.hitColor[1] += SPR_STATIC_LIGHTING(1);
        segment.hitColor[2] += SPR_STATIC_LIGHTING(2);
        segment.hitColor[3] *= SPR_STATIC_LIGHTING(3);
    }
    return hit;
}

int VIRaster::PickPrimBuffer(VIPickSegment &segment, int buffer, int colors, int pal)
{
    int hit = 0;
    VIPickSegment inModel;
    SPR_VIEW_TO_MODEL->Invert(*SPR_MODELVIEW);
    if (inModel.Init(segment, *SPR_VIEW_TO_MODEL) < 0)
        return -1;
    VIMaterialPal *materials = materialPals[pal];
    VIPrimBuffer *primitives = PrimBuffer(buffer);
    VIColorBuffer *colorBuffer = ColorBuffer(colors);
    if (!Cull(inModel, primitives->box)) {
        if (PrimBuffer(buffer)->type == 2) {
            hit = PickPrimBufferPackVUNC(inModel, *primitives, *colorBuffer, *materials);
            if (hit) {
                if (segment.Init(inModel, *SPR_MODELVIEW) < 0)
                    return -1;
                hit = 1;
            }
        }
    }
    if (hit) {
        segment.hitColor[0] += SPR_STATIC_LIGHTING(0);
        segment.hitColor[1] += SPR_STATIC_LIGHTING(1);
        segment.hitColor[2] += SPR_STATIC_LIGHTING(2);
        segment.hitColor[3] *= SPR_STATIC_LIGHTING(3);
    }
    return hit;
}

// In parts of 32, because so much fits into one packet of the VIF.
int VIRaster::SetObjectBlends(int count, VIMatrix44 *blends)
{
    int done = 0;
    int parts = count / 32;
    int size = count * 4 + parts + 1;
    _sceDmaTag **tag = &dmaTag;
    (*tag)->id = 16;
    (*tag)->next = 0;
    VIQWord *word = (VIQWord *)*tag + 1;
    (*tag)->count = size;
    *tag += size + 1;
    int part;
    while (parts) {
        word->i[0] = 0;
        word->i[1] = 0;
        word->i[2] = 0x10000000;
        word->i[3] = (ObjectBlendsBuffer + done * 4) | 0x6C800000;
        part = 32;
        word++;
        memcpy(word, &blends[done], part * sizeof(VIMatrix44));
        done += part;
        word += part * 4;
        parts--;
    }
    part = count - done;
    if (part) {
        word->i[0] = 0;
        word->i[1] = 0;
        word->i[2] = 0x10000000;
        word->i[3] = (ObjectBlendsBuffer + done * 4) | part << 18 | 0x6C000000;
        memcpy(word + 1, &blends[done], part * sizeof(VIMatrix44));
    }
    return 0;
}

// PC64: registers of the PS2
#define GS_PMODE (*(volatile unsigned long *)0x12000000)
#define GS_DISPFB1 (*(volatile unsigned long *)0x12000070)
#define GS_DISPLAY1 (*(volatile unsigned long *)0x12000080)
#define GS_DISPFB2 (*(volatile unsigned long *)0x12000090)
#define GS_DISPLAY2 (*(volatile unsigned long *)0x120000A0)
#define GS_EXTDATA (*(volatile unsigned long *)0x120000D0)

// The next picture is drawn. Both read circuits show the one that is ready.
int VIRaster::Flip()
{
    sceGsSyncV(0);
    sceGsSwapDBuffDc(&DBuffer, frame);
    int first = DBuffer.draw0[0].frame.value & 511;
    int second = DBuffer.draw1[0].frame.value & 511;
    int even = ~frame & 1;
    GS_PMODE = 0x7F23;
    GS_DISPFB2 = (long)(even ? second : first) | 0x51400;
    GS_DISPLAY2 = 0x1BF9FF0183227CUL;
    GS_DISPFB1 = (long)(even ? second : first) | 0x51400;
    GS_DISPLAY1 = 0x1BF9FF0183327DUL;
    GS_EXTDATA = 0;
    sceGsSyncPath(0, 0);
    frame++;
    return 0;
}
