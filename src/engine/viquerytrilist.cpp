// srs/VIQueryTriList.

#include "viquerytrilist.h"

int VIQueryTriList::Volume(const VIBBox &box)
{
    return box.StoreOutward(planes);
}
