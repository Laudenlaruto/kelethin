// srs/VISurface.

#include "visurface.h"

int VISurface::UnlockPalette()
{
    if (locked != numLevels)
        return -1;
    ReorderPalette();
    locked = -1;
    return 0;
}
