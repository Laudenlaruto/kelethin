// VIQueryTriList: Reset.
#include "viquerytrilist.h"

class VIBBox;

int VIQueryTriList::Reset(const VIBBox &box, const VIVect3 &newDirection, float angle)
{
    count = 0;
    if (Volume(box) < 0)
        return -1;
    direction = newDirection;
    minimum = cosf(angle * (3.1415926f / 180.0f));
    return 0;
}
