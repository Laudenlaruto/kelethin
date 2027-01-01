// VISurface: where its levels and its palette lie in memory, and the tags in front of them for the graphics chip.

#include "../ptrint.h"
#include "visurface.h"

#define ROUND_UP(value, unit) (((value) & ((unit) - 1)) ? (value) - ((value) & ((unit) - 1)) + (unit) : (value))
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define TAGS 64                 // bytes of the tags in front of the pixels
#define VIF_DIRECT 0x50000000
#define GIF_TAG(count) (0x1000000000000000L | (count))
#define GIF_IMAGE (0x8000L << 44)
#define GIF_EOP 0x8000

int VISurface::CalcSurfaceOffsets()
{
    int offset = 0;
    switch (paletteStore) {
    case 2:
        paletteTags = 0;
        paletteSize = TAGS;
        offset = TAGS;
        paletteOffset = offset;
        paletteSize += ROUND_UP(numColors * 4, 16);
        offset += ROUND_UP(numColors * 4, 16);
        paletteQuads = paletteSize >> 4;
        break;
    case 5:
        paletteTags = 0;
        paletteSize = TAGS;
        offset = TAGS;
        paletteOffset = offset;
        paletteSize += ROUND_UP(numColors * 2, 16);
        offset += ROUND_UP(numColors * 2, 16);
        paletteQuads = paletteSize >> 4;
        break;
    default:
        paletteTags = 0;
        paletteOffset = 0;
        paletteSize = 0;
        paletteQuads = 0;
        break;
    }
    int levelWidth = width;
    int levelHeight = height;
    int i;
    for (i = 0; levelWidth >= 16 && levelHeight >= 16 && i < 10 && i < numLevels; i++) {
        int stride = CalcMipLevelStride(levelWidth);
        if (stride < 0)
            return -1;
        int bytes = stride * levelHeight;
        bytes += TAGS;
        levels[i].tags = (unsigned char *)(ptrint)offset;
        levels[i].pixels = offset + TAGS;
        levels[i].stride = stride;
        levels[i].width = levelWidth;
        levels[i].height = levelHeight;
        bytes = ROUND_UP(bytes, 16);
        levels[i].quads = bytes >> 4;
        levelWidth = MAX(levelWidth >> 1, 1);
        levelHeight = MAX(levelHeight >> 1, 1);
        offset += bytes;
    }
    numLevels = i;
    size = offset;
    return 0;
}

union Quad {
    int i[4];
    long l[2];
};

int VISurface::SetDMAHeaders()
{
    Quad *tag;
    if (numColors) {
        paletteTags = data + (ptrint)paletteTags;
        tag = (Quad *)paletteTags;
        tag->i[0] = 0;
        tag->i[1] = 0;
        tag->i[2] = 0;
        tag->i[3] = (paletteQuads - 1) | VIF_DIRECT;
        tag++;
        tag->l[0] = GIF_TAG(1);
        tag->l[1] = 14;
        tag++;
        tag->l[0] = 0;
        tag->l[1] = 83;
        tag++;
        tag->l[0] = (long)((paletteQuads - 4) | GIF_EOP) | GIF_IMAGE;
        tag->l[1] = 0;
    }
    for (int i = 0; i < numLevels; i++) {
        levels[i].tags = data + (ptrint)levels[i].tags;
        tag = (Quad *)levels[i].tags;
        tag->i[0] = 0;
        tag->i[1] = 0;
        tag->i[2] = 0;
        tag->i[3] = (levels[i].quads - 1) | VIF_DIRECT;
        tag++;
        tag->l[0] = GIF_TAG(1);
        tag->l[1] = 14;
        tag++;
        tag->l[0] = 0;
        tag->l[1] = 83;
        tag++;
        tag->l[0] = (long)((levels[i].quads - 4) | GIF_EOP) | GIF_IMAGE;
        tag->l[1] = 0;
    }
    return 0;
}
