// VISurface: Deallocate and CalcMipLevelStride.

#include "visurface.h"

int VISurface::Deallocate()
{
    if (data) {
        delete[] data;
        width = 0;
        height = 0;
        store = VIPIXELS_32;
        index = -1;
        cached = -1;
        locked = -1;
        changed = 1;
        numLevels = 0;
        data = 0;
        size = 0;
    }
    return 0;
}

// Bytes in a row.
int VISurface::CalcMipLevelStride(int width)
{
    switch (store) {
    case 0:
        if (width & 1)
            return (width >> 1) + 1;
        return width >> 1;
    case 1:
        return width;
    case 2:
    case 3:
        return width * 4;
    case 4:
        return width * 3;
    case 5:
        return width * 2;
    }
    return -1;
}
