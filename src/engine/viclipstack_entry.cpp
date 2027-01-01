// VIClipStack::GetEntry.
#include "viclipstack.h"

int VIClipStack::GetEntry(int index, int &numVerts, VIVect3 **verts, int &numPlanes, VIPlane **planes)
{
    VIClipEntry *e = &entries[index];
    numVerts = e->numVertices;
    *verts = &vertices[e->firstVertex];
    numPlanes = e->numPlanes;
    *planes = &this->planes[e->firstPlane];
    return 0;
}
