// srs/VIClipper.
#include "viclipstack.h"

class VIVect3;

int VIClipper::Clear()
{
    if (first.Clear() < 0)
        return -1;
    return second.Clear() < 0 ? -1 : 0;
}
