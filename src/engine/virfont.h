// VIRFont: a font of the renderer: the pictures of all its characters, and a texture with those that are in use.
#ifndef VIRFONT_H
#define VIRFONT_H

#include "../ptrint.h"
#include "vimath.h"
#include "vidictionary.h"
#include "viraster_types.h"

class VIRaster;

class VIRFont : public VIResource {
public:
    struct Char {
        int offset;             // 0x00: of its picture in `data`
        unsigned short size;    // 0x04: of a row
        unsigned short code;    // 0x06
        unsigned short slot;    // 0x08: 0xFFFF while it is not in the texture
        unsigned char width;    // 0x0A
        unsigned char unknownB;
    };
    // A place in the texture.
    struct Slot {
        int offset;             // 0x00
        int next;               // 0x04
        int previous;           // 0x08
        unsigned short character;   // 0x0C
        unsigned short unknownE;
        VIVect2I at;            // 0x10
        VIVect2 corners[4];     // 0x18
    };

    VIRFont();
    ~VIRFont();
    int Init(VIRaster &raster, VIDictionary &dictionary, int newCount, unsigned char *widths, int newHeight, VIBitDepth depth, int opaque);
    int InitChars(unsigned char *widths);
    int InitSlots(VIRaster &raster);
    int CalcMaxWidth(int count, unsigned char *widths);
    int CalcDataSize(unsigned char *widths);
    int CreateResources(VIRaster &raster, VIDictionary &dictionary, int count, int newHeight, VIBitDepth depth, int opaque);
    int ReleaseResources(VIRaster &raster, VIDictionary &dictionary);
    int Allocate();
    int Clear();
    int Lock(VIRaster &raster);
    int Unlock(VIRaster &raster);
    int BeginChar(unsigned short code, int &size, unsigned char **data);
    int EndChar();
    int Palette(int &size, VIPixelStore &store, unsigned char **data);
    int IsPalettized();
    VIPixelStore PixelStore();
    VIPixelStore PalettePixelStore();
    int FindChar(unsigned short code);
    int Cache(VIRaster &raster, const char *text, int limit, int *out);
    int Cache(VIRaster &raster, const unsigned short *text, int limit, int *out);
    int ResetCache(VIRaster &raster);
    int GetWidth(char c);
    int GetWidth(unsigned short c);
    int GetStringWidth(const char *text, int spacing);
    int GetStringWidth(const unsigned short *text, int spacing);

    int locked;                 // 0x08
    int surface;                // 0x0C
    ptrint material;            // 0x10
    int height;                 // 0x14
    int maxWidth;               // 0x18
    VIPixelStore store;         // 0x1C
    VIPixelStore paletteStore;  // 0x20
    int charCount;              // 0x24
    int maxChars;               // 0x28
    int slotCount;              // 0x2C
    int maxSlots;               // 0x30
    int paletteSize;            // 0x34
    int firstSlot;              // 0x38: the one that was not used for the longest time
    int lastSlot;               // 0x3C
    Char *chars;                // 0x40: these four are offsets until the data is there
    Slot *slots;                // 0x44
    unsigned char *palette;     // 0x48
    unsigned char *bits;        // 0x4C
    int size;                   // 0x50
    unsigned char *data;        // 0x54
};

#endif
