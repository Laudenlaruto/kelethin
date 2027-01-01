// srs/VIEESurfCache: emptying the cache back to one free bucket.

#include "vimap.h"
#include "vieesurfcache.h"
#include "vicontainers.h"

int VIEESurfCache::Clear()
{
    if (freeMap.Clear() < 0 || blocks.Clear() < 0)
        return -1;
    if (entries.Clear() < 0)
        return -1;
    int address = (start & 0x1FFF) ? start - (start & 0x1FFF) + 0x2000 : start;
    int firstPage = address >> 13;
    int lastPage = end >> 13;
    if (lastPage < firstPage)
        return -1;
    size = (lastPage - firstPage) << 13;
    VIEEBucket b;
    b.address = address;
    b.size = size;
    b.owner = 0xFF;
    b.freeEntry = -1;
    if (blocks.Add(b) < 0)
        return -1;
    first = -1;
    last = -1;
    used = 0;
    downloads = 0;
    if (AddToFreeMap(blocks.Begin()) < 0)
        return -1;
    return 0;
}
