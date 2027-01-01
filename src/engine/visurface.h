// VISurface: a texture in main memory: its levels, its palette, and the tags that send them to the graphics chip.
#ifndef VISURFACE_H
#define VISURFACE_H

#include "vidictionary.h"
#include "viraster_types.h"

class VIRaster;

class VISurface : public VIResource {
public:
    struct Level {
        int width;              // 0x00
        int height;             // 0x04
        int pixels;             // 0x08: where they begin in `data`
        int stride;             // 0x0C: bytes in a row
        unsigned char *tags;    // 0x10: an offset until SetDMAHeaders()
        int quads;              // 0x14: with the tags
    };

    VISurface();
    ~VISurface();
    int Init(VIRaster &raster, int newWidth, int newHeight, VIBitDepth depth, int newLevels);
    int Allocate();
    int Deallocate();
    int CalcMipLevelStride(int width);
    int CalcSurfaceOffsets();
    int SetDMAHeaders();
    int ReorderPalette();
    int LockPalette(int &count, VIPixelStore &store, unsigned char **pixels);
    int UnlockPalette();
    int LockMipLevel(int level, int &stride, VIPixelStore &store, unsigned char **pixels);
    int UnlockMipLevel(int level);
    bool HasId() const { return id != 0; }
    int Index() const { return index; }     // VIEESurfCache::Cache takes a copy of it

    int width;                  // 0x008
    int height;                 // 0x00C
    VIPixelStore store;         // 0x010
    int index;                  // 0x014: in the renderer's pool
    int cached;                 // 0x018: -1 while it is not in the cache
    int locked;                 // 0x01C: the level that is locked, numLevels for the palette, -1 for none
    int changed;                // 0x020
    int frame;                  // 0x024: when it was given back
    int numColors;              // 0x028: of the palette, 0 for none
    int paletteOffset;          // 0x02C: in `data`
    int paletteSize;            // 0x030: bytes
    VIPixelStore paletteStore;  // 0x034
    unsigned char *paletteTags; // 0x038: an offset until SetDMAHeaders()
    int paletteQuads;           // 0x03C: with the tags
    int numLevels;              // 0x040
    Level levels[10];           // 0x044
    int size;                   // 0x134
    unsigned char *data;        // 0x138
};

#endif
