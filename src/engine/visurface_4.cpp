// srs/VISurface.

#include "visurface.h"

int VISurface::Allocate()
{
    if (size) {
        data = new unsigned char[size];
        if (!data)
            return -1;
    }
    return 0;
}
