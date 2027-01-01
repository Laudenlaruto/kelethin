// VIClipStack::GetTop.

#include "viclipstack.h"

int VIClipStack::GetTop(int &numVertices, VIVect3 **corners, int &numPlanes, VIPlane **sides)
{
    int i = numEntries - 1;
    VIClipEntry *top = &entries.data[i];
    numVertices = top->numVertices;
    *corners = vertices.data + top->firstVertex;
    numPlanes = top->numPlanes;
    *sides = planes.data + top->firstPlane;
    return 0;
}
