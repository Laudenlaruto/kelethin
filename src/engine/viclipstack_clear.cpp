// VIClipStack::Clear.
#include "viclipstack.h"

class VIClipEntry;
class VIVect3;
class VIPlane;

int VIClipStack::Clear()
{
    if (entries.Clear() < 0 || vertices.Clear() < 0 || planes.Clear() < 0 || first.Clear() < 0)
        return -1;
    return second.Clear() < 0 ? -1 : 0;
}
