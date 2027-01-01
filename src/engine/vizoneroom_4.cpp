// srs/VIZoneRoom.
#include "viworld.h"

int VIZoneRoom::Allocate()
{
    if (dataSize) {
        data = new char[dataSize];
        if (!data)
            return -1;
    }
    return 0;
}
