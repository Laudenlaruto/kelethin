// srs/VIEESurfCache.

#include "vieesurfcache.h"

int VIEESurfCache::Init(int base, int size)
{
    end = size;
    start = base;
    hold = 0;
    return Clear() < 0 ? -1 : 0;
}
