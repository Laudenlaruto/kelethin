// VISurface::LockMipLevel.

#include "visurface.h"
#include "viraster_types.h"

// Gives access to one mip level of a surface that is not locked yet: its stride, its format and where its pixels are.
int VISurface::LockMipLevel(int level, int &stride, VIPixelStore &pixelStore, unsigned char **pixels)
{
    if (locked != -1)
        return -1;
    locked = level;
    changed = 1;
    pixelStore = store;
    stride = levels[level].stride;
    *pixels = data + levels[level].pixels;
    return 0;
}
