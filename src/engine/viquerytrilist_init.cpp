// VIQueryTriList: Init.
#include "viquerytrilist.h"

#ifndef FAYDARK_PC
void *operator new[](__SIZE_TYPE__ size) throw();
#endif

int VIQueryTriList::Allocate()
{
    if (capacity) {
        triangles = new VIQueryTri[capacity];
        if (!triangles)
            return -1;
    }
    return 0;
}

int VIQueryTriList::Init(int newCapacity, const VIBBox &box, const VIVect3 &newDirection, float angle)
{
    capacity = newCapacity;
    count = 0;
    if (Allocate() < 0 || clipper.Init(9) < 0 || Volume(box) < 0)
        return -1;
    direction = newDirection;
    minimum = cosf(angle * (3.1415926f / 180.0f));
    return 0;
}
