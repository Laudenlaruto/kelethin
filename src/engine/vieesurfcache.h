// VIEESurfCache: the textures that are in the memory of the graphics chip.
#ifndef VIEESURFCACHE_H
#define VIEESURFCACHE_H

#include "vicontainers.h"
#include "vimap.h"
#include "vimaterial.h"
#include "visurface.h"
#include "viraster_types.h"

#define VISURFACE_PAGE 0x2000   // the size of a page of the surface memory
#define VISURFACE_NOBODY 0xFF   // owner of the pages that are free for any size
#define RoundUp(value, unit) (((value) & ((unit) - 1)) ? (value) - ((value) & ((unit) - 1)) + (unit) : (value))

class VIRaster;

struct VIEEBucket {
    int address;                // 0x00
    int size;                   // 0x04
    int owner;                  // 0x08
    int freeEntry;              // 0x0C: in the map of free blocks, or -1
};

struct VIEESurfAlloc {
    int block;                  // 0x00
    int bank;                   // 0x04: the format
    int size;                   // 0x08
};

struct VIEESurfCacheInfo {
    VIEESurfAlloc palette;      // 0x00
    int paletteAddress;         // 0x0C
    VIEESurfAlloc pixels;       // 0x10
    int numLevels;              // 0x1C
    int levels[10];             // 0x20: their addresses
    int next;                   // 0x48: in the order of use
    int previous;               // 0x4C
    int key;                    // 0x50
};

class VIEESurfCache {
public:
    int Init(int newStart, int newEnd);
    int Clear();
    int EnableDownloads(int enable);
    int DebugVerify();
    int Cache(VISurface &surface, VIMaterial &material, VIMaterialPass &pass, VIRaster &raster, _sceDmaTag **tag, int locked);
    int CalcCacheInfo(VISurface &surface, VIEESurfCacheInfo &info);
    int Set(VISurface &surface, VIEESurfCacheInfo &info, VIMaterialPass &pass);
    int Allocate(VIEESurfAlloc &wanted);
    int Deallocate(VIEESurfAlloc &allocation);
    int Download(VISurface &surface, VIEESurfCacheInfo &info, _sceDmaTag **tag);
    int ConstructDMAPacket(VISurface &surface, VIEESurfCacheInfo &info, _sceDmaTag **tag);
    int AddToFreeMap(int block);
    int RemoveFromFreeMap(int block);
    int FindFree(VIEESurfAlloc &wanted);
    int FindLRU(VIEESurfAlloc &wanted, VIRaster &raster);
    int MoveToLRUEnd(int entry);
    int RemoveFromLRU(int entry);
    int Decache(VISurface &surface);
    int Log2(int value);
    void Use(int entry, int locked);

    static int Key[];           // [0]: for the next texture that is sent

    int start;                  // 0x00: the memory it may use
    int end;                    // 0x04
    int first;                  // 0x08: used longest ago
    int last;                   // 0x0C
    int hold;                   // 0x10: nothing is sent
    int used;                   // 0x14
    int size;                   // 0x18: whole pages between start and end
    int downloads;              // 0x1C: how many
    VIPool<VIEEBucket> blocks;  // 0x20
    VIMap<int, VIEESurfCacheInfo> entries;  // 0x38
    VIMultiMap<unsigned int, int> freeMap;  // 0x4C: by bank and size
};
extern VIEESurfCache SurfCache;

#endif
