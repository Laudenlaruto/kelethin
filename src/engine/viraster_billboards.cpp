// VIRaster::BeginBillboards: the start of a list of squares that face the camera.
#define VIMATRIX44_CTOR
#include "vimath.h"
#include "viraster_types.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "vibillboard.h"

extern "C" void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);

// Sixteen bytes of what goes to the graphics chip.

// In the scratchpad.
// PC64: addresses in the PS2's scratchpad
#define SPR_MODELVIEW ((VIMatrix44 *)0x70000000)
#define SPR_PROJECTION ((VIMatrix44 *)0x70000040)
#define SPR_MODELVIEW_PROJECTION ((VIMatrix44 *)0x70000080)
#define SPR_CLIP_TO_SCREEN ((VIMatrix44 *)0x700000C0)

struct VIBillboard;

extern "C" long VIBbInit[], VIBbRender[];

// the next word of the packet
#define INTS(a, b, c, d) \
    word->i[0] = a; \
    word->i[1] = b; \
    word->i[2] = c; \
    word->i[3] = d; \
    word++;
#define LONGS(a, b) \
    word->l[0] = a; \
    word->l[1] = b; \
    word++;

static inline void EndPacket(_sceDmaTag **tag, int size)
{
    (*tag)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = size;
    *tag += size + 1;
}

int VIRaster::BeginBillboards(VIBillboard **out, int count)
{
    if (count > 80)
        count = 80;
    VIMaterial *current = Material(material);
    if (count > 0) {
        if (microcode != MICRO_BILLBOARD)
            UploadBillboardMicro(&dmaTag);
        VIQWord *word;
        if (matrixDirty) {
            CalcMatrices();
            VIMatrix44 toScreen;
            word = (VIQWord *)dmaTag;
            word++;
            INTS(0, 0, 0x13000000, 0x6C0C0000)
            memcpy(word, SPR_MODELVIEW, sizeof(VIMatrix44));
            word += 4;
            toScreen.Mul(*SPR_PROJECTION, *SPR_CLIP_TO_SCREEN);
            memcpy(word, &toScreen, sizeof(VIMatrix44));
            word += 4;
            memcpy(word, SPR_MODELVIEW_PROJECTION, sizeof(VIMatrix44));
            word += 4;
            INTS(0, 0, 0, 0x6C040010)
            LONGS(0xB000000000008000, 0x44242424421)
            LONGS(0x202A400000008001, 0x42)
            INTS(0, 0, 0x3F800000, 0)
            INTS(0x2000, 0x2000, 0x2000, 0)
            // the places in the texture, x and y of 28 corners: 0, 0.5 or 1
            INTS(0, 0, 0, 0x6C1C0020)
            LONGS(0x3F80000000000000, 0x3F800000)
            LONGS(0, 0x3F800000)
            LONGS(0x3F8000003F800000, 0x3F800000)
            LONGS(0x3F800000, 0x3F800000)
            LONGS(0x3F00000000000000, 0x3F800000)
            LONGS(0, 0x3F800000)
            LONGS(0x3F0000003F000000, 0x3F800000)
            LONGS(0x3F000000, 0x3F800000)
            LONGS(0x3F0000003F000000, 0x3F800000)
            LONGS(0x3F000000, 0x3F800000)
            LONGS(0x3F0000003F800000, 0x3F800000)
            LONGS(0x3F800000, 0x3F800000)
            LONGS(0x3F80000000000000, 0x3F800000)
            LONGS(0x3F00000000000000, 0x3F800000)
            LONGS(0x3F8000003F000000, 0x3F800000)
            LONGS(0x3F0000003F000000, 0x3F800000)
            LONGS(0x3F8000003F000000, 0x3F800000)
            LONGS(0x3F0000003F000000, 0x3F800000)
            LONGS(0x3F8000003F800000, 0x3F800000)
            LONGS(0x3F0000003F800000, 0x3F800000)
            LONGS(0x3F80000000000000, 0x3F800000)
            LONGS(0, 0x3F800000)
            LONGS(0x3F8000003F000000, 0x3F800000)
            LONGS(0x3F000000, 0x3F800000)
            LONGS(0x3F8000003F000000, 0x3F800000)
            LONGS(0x3F000000, 0x3F800000)
            LONGS(0x3F8000003F800000, 0x3F800000)
            LONGS(0x3F800000, 0x3F800000)
            INTS(0, 0, 0, 0x6C02000C)
            word->f[0] = 1.0f;
            word->f[1] = 1.0f;
            word->f[2] = 1.0f;
            word->f[3] = 1.0f;
            word++;
            if (current->layers[0].blendMode == 0) {
                word->f[0] = offsetX;
                word->f[1] = offsetY;
                word->f[2] = 128.0f;
                word->f[3] = 128.0f;
                word++;
            } else {
                word->f[0] = offsetX;
                word->f[1] = offsetY;
                word->f[2] = 128.0f;
                word->f[3] = 64.0f;
                word++;
            }
            word->i[0] = 0;
            word->i[1] = 0;
            word->i[2] = 0;
            word->i[3] = 0x14000000;
            VIQWord *start = (VIQWord *)dmaTag;
            EndPacket(&dmaTag, word - start);
            FlushDMABufferIfFull();
            matrixDirty = 0;
        }
        word = (VIQWord *)dmaTag;
        word++;
        word->i[0] = 0;
        word->i[1] = 0;
        word->i[2] = 0x13000000;
        word->i[3] = (count * 3 + 1) << 16 | 0x6C008000;
        word++;
        word->i[0] = count;
        word->i[1] = 0;
        word->i[2] = 0;
        word->i[3] = 0;
        word++;
        *out = (VIBillboard *)word;
    } else {
        *out = 0;
        count = 0;
    }
    billboards = count;
    return count;
}

int VIRaster::EndBillboards()
{
    if (billboards <= 0)
        return -1;
    VIQWord *start = (VIQWord *)dmaTag + 1;
    start[billboards * 3 - 1].i[3] |= 0x100;
    VIQWord *word = start + billboards * 3 + 2;
    word->i[0] = 0;
    word->i[1] = 0;
    word->i[2] = 0;
    word->i[3] = (VIBbRender - VIBbInit) | 0x15000000;
    word++;
    EndPacket(&dmaTag, word - start);
    FlushDMABufferIfFull();
    billboards = 0;
    return 0;
}
