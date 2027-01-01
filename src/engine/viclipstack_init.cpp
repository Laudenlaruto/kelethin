// srs/VIClipStack: Init and Pop.
#include "viclipstack.h"

class VIVect3;
class VIPlane;

int VIClipStack::Init()
{
    if (entries.Init(500) < 0)
        return -1;
    if (vertices.Init(2000) < 0)
        return -1;
    if (planes.Init(2000) < 0)
        return -1;
    if (first.Init(32) < 0)
        return -1;
    if (second.Init(32) < 0)
        return -1;
    Reset();
    return 0;
}

int VIClipStack::Pop()
{
    int last = numEntries - 1;
    VIClipEntry &entry = entries[last];
    numVertices -= entry.numVertices;
    numPlanes -= entry.numPlanes;
    numEntries = last;
    return 0;
}
