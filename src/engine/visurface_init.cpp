// VISurface: its size and format, the header of its transfer, and its palette.

#include "visurface.h"
#include "viraster_types.h"

class VIRaster;

// 12 instructions differ: retail keeps this in a0, ours moves it.
// The hardware wants the second and the third row of eight of every 32 colors the other way round.
int VISurface::ReorderPalette()
{
    if (store == VIPIXELS_8) {
        switch (paletteStore) {
        case VIPIXELS_16: {
            for (int i = 0; i < numColors; i += 32) {
                unsigned short *a = (unsigned short *)(data + (paletteOffset + i * 2)) + 8;
                unsigned short *b = (unsigned short *)(data + (paletteOffset + i * 2)) + 16;
                for (int j = 0; j < 8; j++) {
                    unsigned short color = *a;
                    *a++ = *b;
                    *b++ = color;
                }
            }
            break;
        }
        case VIPIXELS_32: {
            for (int i = 0; i < numColors; i += 32) {
                int *a = (int *)(data + (paletteOffset + i * 4)) + 8;
                int *b = (int *)(data + (paletteOffset + i * 4)) + 16;
                for (int j = 0; j < 8; j++) {
                    int color = *a;
                    *a++ = *b;
                    *b++ = color;
                }
            }
            break;
        }
        default:
            return -1;
        }
    }
    return 0;
}

int VISurface::Init(VIRaster &raster, int newWidth, int newHeight, VIBitDepth depth, int newLevels)
{
    if (Deallocate() < 0)
        return -1;
    width = newWidth;
    height = newHeight;
    numLevels = newLevels;
    switch (depth) {
    case VIBITDEPTH_32:
    case VIBITDEPTH_24:
        store = VIPIXELS_32;
        numColors = 0;
        paletteStore = VIPIXELS_32;
        break;
    case VIBITDEPTH_16:
        numColors = 0;
        store = VIPIXELS_16;
        paletteStore = VIPIXELS_32;
        break;
    case VIBITDEPTH_8:
        store = VIPIXELS_8;
        numColors = 256;
        paletteStore = VIPIXELS_32;
        break;
    case VIBITDEPTH_4:
        store = VIPIXELS_4;
        numColors = 16;
        paletteStore = VIPIXELS_32;
        break;
    default:
        return -1;
    }
    if (CalcSurfaceOffsets() < 0)
        return -1;
    if (Allocate() < 0)
        return -1;
    return SetDMAHeaders() < 0 ? -1 : 0;
}

int VISurface::LockPalette(int &count, VIPixelStore &pixelStore, unsigned char **pixels)
{
    if (locked != -1)
        return -1;
    ReorderPalette();
    locked = numLevels;
    changed = 1;
    if (!numColors) {
        count = 0;
        *pixels = 0;
        pixelStore = store;
    } else {
        count = numColors;
        *pixels = data + paletteOffset;
        pixelStore = paletteStore;
    }
    return 0;
}
