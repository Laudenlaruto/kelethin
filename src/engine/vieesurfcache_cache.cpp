// VIEESurfCache: bringing a texture into the graphics chip's memory, and the registers for it.
#include "vieesurfcache.h"

int VIEESurfCache::RemoveFromFreeMap(int block)
{
    int entry = blocks[block].freeEntry;
    if (entry < 0)
        return -1;
    if (freeMap.Erase(entry) < 0)
        return -1;
    blocks[block].freeEntry = -1;
    return 0;
}

inline void VIEESurfCache::Use(int entry, int locked)
{
    if (!locked)
        MoveToLRUEnd(entry);
    else
        RemoveFromLRU(entry);
}

int VIEESurfCache::Cache(VISurface &surface, VIMaterial &material, VIMaterialPass &pass, VIRaster &raster, _sceDmaTag **tag, int locked)
{
    if (surface.changed) {
        if (Decache(surface) < 0)
            return -1;
    }
    int entry;
    int cached = surface.cached;
    if (cached != -1) {
        entry = cached;
        Use(entry, locked);
        if (material.dirty || entries[entry].key != pass.key) {
            if (Set(surface, entries[entry], pass) < 0)
                return -1;
            material.dirty = 1;
            pass.key = entries[entry].key;
        }
        return 0;
    }
    VIEESurfCacheInfo info;
    if (CalcCacheInfo(surface, info) < 0)
        return -1;
    if (surface.numColors) {
        if (FindLRU(info.palette, raster) < 0)
            return -1;
        info.paletteAddress += blocks[info.palette.block].address;
        if (Allocate(info.palette) < 0)
            return -1;
    }
    if (FindLRU(info.pixels, raster) < 0)
        return -1;
    for (int i = 0; i < info.numLevels; i++)
        info.levels[i] += blocks[info.pixels.block].address;
    if (Allocate(info.pixels) < 0)
        return -1;
    entry = entries.Insert(surface.Index(), info);
    if (entry < 0)
        return -1;
    surface.cached = entry;
    if (!locked)
        MoveToLRUEnd(entry);
    if (!hold) {
        if (Download(surface, entries[entry], tag) < 0)
            return -1;
    }
    material.dirty = 1;
    pass.key = entries[entry].key;
    if (Set(surface, entries[entry], pass) < 0)
        return -1;
    surface.changed = 0;
    return 1;
}

int VIEESurfCache::CalcCacheInfo(VISurface &surface, VIEESurfCacheInfo &info)
{
    if (surface.numColors) {
        switch (surface.paletteStore) {
        case 5:
            info.paletteAddress = 0;
            info.palette.bank = 2;
            info.palette.size = surface.numColors * 2;
            break;
        case 3:
            info.paletteAddress = 0;
            info.palette.bank = 1;
            info.palette.size = surface.numColors * 4;
            break;
        case 2:
            info.paletteAddress = 0;
            info.palette.bank = 0;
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
        info.pixels.bank = 20;
        break;
    case 1:
        info.pixels.bank = 19;
        break;
    case 5:
        info.pixels.bank = 2;
        break;
    case 3:
        info.pixels.bank = 1;
        break;
    case 2:
        info.pixels.bank = 0;
        break;
    default:
        return -1;
    }
    info.pixels.size = 0;
    info.next = -1;
    info.previous = -1;
    info.key = -1;
    info.numLevels = 0;
    int width = surface.width;
    int height = surface.height;
    for (int i = 0; i < surface.numLevels && width >= 16 && height >= 16; i++) {
        int size;
        int pageWidth;
        int pageHeight;
        info.levels[info.numLevels] = info.pixels.size;
        switch (info.pixels.bank) {
        case 20:
            pageWidth = width < 128 ? 128 : width;
            if (width > 128)
                pageHeight = height < 128 ? 128 : height;
            else
                pageHeight = height;
            size = pageWidth * pageHeight >> 1;
            break;
        case 19:
            pageWidth = width < 128 ? 128 : width;
            if (width > 128)
                pageHeight = height < 64 ? 64 : height;
            else
                pageHeight = height;
            size = pageWidth * pageHeight;
            break;
        case 2:
            pageWidth = width < 64 ? 64 : width;
            if (width > 64)
                pageHeight = height < 64 ? 64 : height;
            else
                pageHeight = height;
            size = pageWidth * pageHeight * 2;
            break;
        case 0:
            pageWidth = width < 64 ? 64 : width;
            if (width > 64)
                pageHeight = height < 32 ? 32 : height;
            else
                pageHeight = height;
            size = pageWidth * pageHeight * 4;
            break;
        case 1:
            pageWidth = width < 64 ? 64 : width;
            if (width > 64)
                pageHeight = height < 32 ? 32 : height;
            else
                pageHeight = height;
            size = pageWidth * pageHeight * 4;
            break;
        default:
            return -1;
        }
        int rounded = RoundUp(size, 256);
        info.pixels.size += rounded;
        info.numLevels++;
        width >>= 1;
        height >>= 1;
    }
    info.pixels.size = RoundUp(info.pixels.size, VISURFACE_PAGE);
    return 0;
}

#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define ISINDEXED(bank) ((bank) == 19 || (bank) == 20)
#define MIPTBP(p1, w1, p2, w2, p3, w3) ((long)(p1) >> 8 | (long)(w1) << 14 | ((long)(p2) >> 8) << 20 | (long)(w2) << 34 | ((long)(p3) >> 8) << 40 | (long)(w3) << 54)

#define REGISTER(name, i) (pass.registers[VIMaterialPass::name].l[i])

// The four texture registers of a pass (TEX0, TEX1, MIPTBP1, MIPTBP2), each with its number behind it. When the surface has no palette, MIPTBP2 gets
// the addresses of the levels 1 to 3 again, not those of 4 to 6 (0x1132a5c; a slip of the original).
int VIEESurfCache::Set(VISurface &surface, VIEESurfCacheInfo &info, VIMaterialPass &pass)
{
    int width = surface.width;
    int height = surface.height;
    int palettized = surface.numColors != 0;
    int bufferWidth;
    if (!ISINDEXED(info.pixels.bank))
        bufferWidth = MAX(width >> 6, 1);
    else
        bufferWidth = MAX(width >> 6, 2);
    int logWidth = Log2(width);
    int logHeight = Log2(height);
    long value = (long)info.levels[0] >> 8 | (long)info.pixels.bank << 20 | (long)(logHeight - 1) << 30 | (long)(logWidth - 1) << 26 | 1L << 34 | (long)bufferWidth << 14;
    if ((pass.flags & 1) == 0)
        value |= 1L << 35;
    long tex0 = palettized ? value | ((long)info.paletteAddress >> 8) << 37 | (long)info.palette.bank << 51 : value;
    value = tex0;
    if (palettized)
        value |= 1L << 61;
    REGISTER(TEX0, 0) = value;
    REGISTER(TEX0, 1) = 6;
    if (!(pass.flags & 8))
        REGISTER(TEX1, 0) = (long)(info.numLevels - 1) << 2 | ((long)(int)(pass.lodBias * -127.0f) << 56) >> 24 | 352;
    else
        REGISTER(TEX1, 0) = (long)(info.numLevels - 1) << 2 | ((long)(int)(pass.lodBias * -127.0f) << 56) >> 24 | 320;
    REGISTER(TEX1, 1) = 20;
    if (!ISINDEXED(info.pixels.bank))
        REGISTER(MIPTBP1, 0) = MIPTBP(info.levels[1], MAX(width >> 7, 1), info.levels[2], MAX(width >> 8, 1), info.levels[3], MAX(width >> 9, 1));
    else
        REGISTER(MIPTBP1, 0) = MIPTBP(info.levels[1], MAX(width >> 7, 2), info.levels[2], MAX(width >> 8, 2), info.levels[3], MAX(width >> 9, 2));
    REGISTER(MIPTBP1, 1) = 52;
    if (!ISINDEXED(info.pixels.bank))
        REGISTER(MIPTBP2, 0) = MIPTBP(info.levels[1], MAX(width >> 10, 1), info.levels[2], MAX(width >> 11, 1), info.levels[3], MAX(width >> 12, 1));
    else
        REGISTER(MIPTBP2, 0) = MIPTBP(info.levels[4], MAX(width >> 10, 2), info.levels[5], MAX(width >> 11, 2), info.levels[6], MAX(width >> 12, 2));
    REGISTER(MIPTBP2, 1) = 54;
    return 0;
}

int VIEESurfCache::Allocate(VIEESurfAlloc &wanted)
{
    int block = wanted.block;
    int added;
    VIEEBucket rest;
    int size = freeMap.Key(blocks[block].freeEntry) & 0xFFFFFF;
    if (RemoveFromFreeMap(block) < 0)
        return -1;
    if (blocks[block].owner == VISURFACE_NOBODY && size - wanted.size >= VISURFACE_PAGE) {
        int end = blocks[block].address + wanted.size;
        rest.address = RoundUp(end, VISURFACE_PAGE);
        rest.size = size - (rest.address - blocks[block].address);
        rest.owner = VISURFACE_NOBODY;
        rest.freeEntry = -1;
        added = blocks.Insert(rest, blocks.Next(block));
        if (added < 0)
            return -1;
        if (AddToFreeMap(added) < 0)
            return -1;
        size -= rest.size;
    }
    if (size > wanted.size) {
        rest.address = blocks[block].address + wanted.size;
        rest.size = size - wanted.size;
        rest.owner = wanted.bank;
        rest.freeEntry = -1;
        added = blocks.Insert(rest, blocks.Next(block));
        if (added < 0)
            return -1;
        if (AddToFreeMap(added) < 0)
            return -1;
    }
    blocks[block].size = wanted.size;
    blocks[block].owner = wanted.bank;
    blocks[block].freeEntry = -1;
    used += wanted.size;
    return 0;
}
