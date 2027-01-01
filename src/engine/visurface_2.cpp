// srs/VISurface.

#include "visurface.h"

int VISurface::UnlockMipLevel(int level)
{
    if (locked != level)
        return -1;
    locked = -1;
    return 0;
}
