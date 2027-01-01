// srs/VIQueryTriList.
#include "viquerytrilist.h"

int VIQueryTriList::Clear()
{
    if (triangles) {
        delete[] triangles;
        triangles = 0;
    }
    count = 0;
    capacity = 0;
    return 0;
}
