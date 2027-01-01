// The small types that the renderer's classes share: enums, quadwords and DMA tags. It includes only viblendmode.h.
#ifndef VIRASTER_TYPES_H
#define VIRASTER_TYPES_H

#include "viblendmode.h"

// How a surface keeps its pixels: the numbers of bytes are in VISurface::CalcMipLevelStride.
enum VIPixelStore { VIPIXELS_4, VIPIXELS_8, VIPIXELS_32, VIPIXELS_32B, VIPIXELS_24, VIPIXELS_16 };
enum VIBitDepth { VIBITDEPTH_4, VIBITDEPTH_8, VIBITDEPTH_16, VIBITDEPTH_24, VIBITDEPTH_32 };

enum VIMaterialFillType { VIMATERIALFILL_SOLID, VIMATERIALFILL_WIRE };
enum VIMaterialWrapMode { VIWRAP_0, VIWRAP_1, VIWRAP_2, VIWRAP_3 };     // 1 clamps u, 2 clamps v, 3 both

enum VIPrimBufferType {         // the kinds that the renderer has no program for occur in the parser of the files only
    PRIMBUFFER_VUNC,
    PRIMBUFFER_VUNCBW = 1,
    PRIMBUFFER_PACKVUNC = 2,
    PRIMBUFFER_VUNBW = 3,
    PRIMBUFFER_PACKVUNCG = 4,
    PRIMBUFFER_PACKVUNBW = 5,
    PRIMBUFFER_VUNCG = 6,
    PRIMBUFFER_VU = 7,
    PRIMBUFFER_PACKVU = 8
};

// Which program the vector unit has.
enum VIMicroProgram { MICRO_NONE, MICRO_RASTER, MICRO_BILLBOARD };

// Sixteen bytes of what goes to the graphics chip.
union VIQWord {
    int i[4];
    unsigned int w[4];
    float f[4];
    unsigned long l[2];
} __attribute__((aligned(16)));

// sceDmaTag of libdma.h
// PC64: 24 bytes here, but the lists for the chip count each tag as one quadword (tag + 1, count, the sizes of the buffers)
struct _sceDmaTag {
    unsigned short count;       // 0x00: quadwords
    unsigned char mark;
    unsigned char id;           // 0x03
    _sceDmaTag *next;           // 0x04
    int p[2];                   // 0x08
};

#endif
