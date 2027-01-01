// VIEESurfCache: how much of the graphics chip's memory a texture needs, and the registers that select it.
#include "vieesurfcache.h"

#define VIMAX(a, b) ((a) < (b) ? (b) : (a))

// The formats of the chip.
enum { GS_PSMCT32 = 0, GS_PSMCT24 = 1, GS_PSMCT16 = 2, GS_PSMT8 = 19, GS_PSMT4 = 20 };

int VIEESurfCache::CalcCacheInfo(VISurface &surface, VIEESurfCacheInfo &info)
{
    if (surface.numColors) {
        switch (surface.paletteStore) {
        case 5:
            info.paletteAddress = 0;
            info.palette.bank = GS_PSMCT16;
            info.palette.size = surface.numColors * 2;
            break;
        case 3:
            info.paletteAddress = 0;
            info.palette.bank = GS_PSMCT24;
            info.palette.size = surface.numColors * 4;
            break;
        case 2:
            info.paletteAddress = 0;
            info.palette.bank = GS_PSMCT32;
            info.palette.size = surface.numColors * 4;
            break;
        default:
            return -1;
        }
        info.palette.size = RoundUp(info.palette.size, 256);
    } else {
        info.paletteAddress = 0;
        info.palette.bank = 0;
        info.palette.size = 0;
    }
    switch (surface.store) {
    case 0:
        info.pixels.bank = GS_PSMT4;
        break;
    case 1:
        info.pixels.bank = GS_PSMT8;
        break;
    case 5:
        info.pixels.bank = GS_PSMCT16;
        break;
    case 3:
        info.pixels.bank = GS_PSMCT24;
        break;
    case 2:
        info.pixels.bank = GS_PSMCT32;
        break;
    default:
        return -1;
    }
    info.pixels.size = 0;
    info.key = -1;
    info.next = -1;
    info.previous = -1;
    info.numLevels = 0;
    int width = surface.width;
    int height = surface.height;
    for (int i = 0; i < surface.numLevels && width >= 16 && height >= 16; i++) {
        info.levels[info.numLevels] = info.pixels.size;
        int size;
        int pageWidth;
        int pageHeight;
        switch (info.pixels.bank) {
        case GS_PSMT4:
            pageWidth = VIMAX(width, 128);
            if (width > 128) {
                if (height < 128)
                    pageHeight = 128;
                else
                    pageHeight = height;
            } else {
                pageHeight = height;
            }
            size = (pageWidth * pageHeight) >> 1;
            break;
        case GS_PSMT8:
            pageWidth = VIMAX(width, 128);
            if (width > 128) {
                if (height < 64)
                    pageHeight = 64;
                else
                    pageHeight = height;
            } else {
                pageHeight = height;
            }
            size = pageWidth * pageHeight;
            break;
        case GS_PSMCT16:
            pageWidth = VIMAX(width, 64);
            if (width > 64) {
                if (height < 64)
                    pageHeight = 64;
                else
                    pageHeight = height;
            } else {
                pageHeight = height;
            }
            size = pageWidth * pageHeight * 2;
            break;
        case GS_PSMCT24:
        case GS_PSMCT32:
            pageWidth = VIMAX(width, 64);
            if (width > 64) {
                if (height < 32)
                    pageHeight = 32;
                else
                    pageHeight = height;
            } else {
                pageHeight = height;
            }
            size = pageWidth * pageHeight * 4;
            break;
        default:
            return -1;
        }
        size = RoundUp(size, 256);
        info.pixels.size += size;
        info.numLevels++;
        width >>= 1;
        height >>= 1;
    }
    info.pixels.size = RoundUp(info.pixels.size, VISURFACE_PAGE);
    return 0;
}

int VIEESurfCache::Set(VISurface &surface, VIEESurfCacheInfo &info, VIMaterialPass &pass)
{
    int width = surface.width;
    int height = surface.height;
    int stride = VIMAX(width >> 6, 2);
    bool palette = surface.numColors != 0;
    if (info.pixels.bank != GS_PSMT8 && info.pixels.bank != GS_PSMT4)
        stride = (width >> 6) > 0 ? width >> 6 : 1;
    unsigned long value = ((long)(info.levels[0] >> 8) | (long)stride << 14) | ((long)(Log2(width) - 1) << 26 | (long)(Log2(height) - 1) << 30) | (long)info.pixels.bank << 20 | 1L << 34;
    if ((pass.flags & 1) == 0)
        value |= 1L << 35;
    if (palette)
        value = value | (long)(info.paletteAddress >> 8) << 37 | (long)info.palette.bank << 51;
    if (palette)
        value |= 1L << 61;
    pass.registers[VIMaterialPass::TEX0].l[0] = value;
    pass.registers[VIMaterialPass::TEX0].l[1] = 6;
    int filter;
    if ((pass.flags & 8) == 0)
        filter = 352;
    else
        filter = 320;
    pass.registers[VIMaterialPass::TEX1].l[0] = (long)(info.numLevels - 1) << 2 | (long)(signed char)(int)(pass.lodBias * -127.0f) << 32 | filter;
    pass.registers[VIMaterialPass::TEX1].l[1] = 20;
    int stride1, stride2, stride3;
    if (info.pixels.bank != GS_PSMT8 && info.pixels.bank != GS_PSMT4) {
        stride1 = VIMAX(width >> 7, 1);
        stride2 = VIMAX(width >> 8, 1);
        stride3 = VIMAX(width >> 9, 1);
        value = ((long)(info.levels[1] >> 8) | (long)stride3 << 54) | ((long)stride2 << 34 | (long)(info.levels[2] >> 8) << 20) | ((long)stride1 << 14 | (long)(info.levels[3] >> 8) << 40);
    } else {
        stride1 = VIMAX(width >> 7, 2);
        stride2 = VIMAX(width >> 8, 2);
        stride3 = VIMAX(width >> 9, 2);
        value = ((long)(info.levels[1] >> 8) | (long)stride3 << 54) | ((long)stride2 << 34 | (long)(info.levels[2] >> 8) << 20) | ((long)stride1 << 14 | (long)(info.levels[3] >> 8) << 40);
    }
    pass.registers[VIMaterialPass::MIPTBP1].l[0] = value;
    pass.registers[VIMaterialPass::MIPTBP1].l[1] = 52;
    if (info.pixels.bank != GS_PSMT8 && info.pixels.bank != GS_PSMT4) {
        stride1 = VIMAX(width >> 10, 1);
        stride2 = VIMAX(width >> 11, 1);
        stride3 = VIMAX(width >> 12, 1);
        value = ((long)(info.levels[1] >> 8) | (long)stride3 << 54) | ((long)stride2 << 34 | (long)(info.levels[2] >> 8) << 20) | ((long)stride1 << 14 | (long)(info.levels[3] >> 8) << 40);
    } else {
        stride1 = VIMAX(width >> 10, 2);
        stride2 = VIMAX(width >> 11, 2);
        stride3 = VIMAX(width >> 12, 2);
        value = ((long)(info.levels[4] >> 8) | (long)stride3 << 54) | ((long)stride2 << 34 | (long)(info.levels[5] >> 8) << 20) | ((long)stride1 << 14 | (long)(info.levels[6] >> 8) << 40);
    }
    pass.registers[VIMaterialPass::MIPTBP2].l[0] = value;
    pass.registers[VIMaterialPass::MIPTBP2].l[1] = 54;
    return 0;
}

static inline void AddRef(_sceDmaTag *&tag, int count, void *data)
{
    tag->id = 48;
    tag->next = (_sceDmaTag *)data;
    tag->count = count;
    tag++;
}

int VIEESurfCache::ConstructDMAPacket(VISurface &surface, VIEESurfCacheInfo &info, _sceDmaTag **tag)
{
    VIQWord *word;
    if (surface.numColors) {
        (*tag)->id = 16;
        (*tag)->next = 0;
        (*tag)->count = 5;
        VIQWord *words = (VIQWord *)*tag;
        *tag += 6;
        word = words + 1;
        word->i[0] = 0;
        word->i[1] = 0;
        word->i[2] = 0x11000000;
        word->i[3] = 0x50000000 | 4;
        word = words + 2;
        word->l[0] = 1UL << 60 | 0x8003;
        word->l[1] = 14;
        word = words + 3;
        if (info.pixels.bank == GS_PSMT4) {
            word->l[0] = (long)(info.paletteAddress >> 8) << 32 | (long)info.palette.bank << 56 | 1L << 48;
            word->l[1] = 80;
            word = words + 4;
            word->l[0] = 0;
            word->l[1] = 81;
            word = words + 5;
            word->l[0] = 8 | 2L << 32;
            word->l[1] = 82;
        } else {
            word->l[0] = (long)(info.paletteAddress >> 8) << 32 | (long)info.palette.bank << 56 | 1L << 48;
            word->l[1] = 80;
            word = words + 4;
            word->l[0] = 0;
            word->l[1] = 81;
            word = words + 5;
            word->l[0] = 16 | 16L << 32;
            word->l[1] = 82;
        }
        AddRef(*tag, surface.paletteQuads, surface.paletteTags);
    }
    int width = surface.width;
    int height = surface.height;
    for (int i = 0; i < info.numLevels; i++) {
        (*tag)->id = 16;
        (*tag)->next = 0;
        (*tag)->count = 5;
        VIQWord *words = (VIQWord *)*tag;
        *tag += 6;
        word = words + 1;
        word->i[0] = 0;
        word->i[1] = 0;
        int hasPalette = 0;
        if (surface.numColors)
            hasPalette = 1;
        if (!hasPalette)
            word->i[2] = 0x11000000;
        else
            word->i[2] = 0;
        word->i[3] = 0x50000000 | 4;
        word = words + 2;
        word->l[0] = 1UL << 60 | 0x8003;
        word->l[1] = 14;
        word = words + 3;
        if (info.pixels.bank != GS_PSMT8 && info.pixels.bank != GS_PSMT4) {
            word->l[0] = (long)(info.levels[i] >> 8) << 32 | (long)VIMAX(width >> 6, 1) << 48 | (long)info.pixels.bank << 56;
            word->l[1] = 80;
            word = words + 4;
        } else {
            word->l[0] = (long)(info.levels[i] >> 8) << 32 | (long)VIMAX(width >> 6, 2) << 48 | (long)info.pixels.bank << 56;
            word->l[1] = 80;
            word = words + 4;
        }
        word->l[0] = 0;
        word->l[1] = 81;
        word++;
        word->l[0] = (long)width | (long)height << 32;
        word->l[1] = 82;
        AddRef(*tag, surface.levels[i].quads, surface.levels[i].tags);
        width >>= 1;
        height >>= 1;
    }
    (*tag)->id = 16;
    (*tag)->next = 0;
    (*tag)->count = 3;
    VIQWord *words = (VIQWord *)*tag;
    *tag += 4;
    word = words + 1;
    word->i[0] = 0;
    word->i[1] = 0;
    word->i[2] = 0;
    word->i[3] = 0x50000000 | 2;
    word = words + 2;
    word->l[0] = 1UL << 60 | 0x8001;
    word->l[1] = 14;
    word = words + 3;
    word->l[0] = 1;
    word->l[1] = 63;
    return 0;
}
