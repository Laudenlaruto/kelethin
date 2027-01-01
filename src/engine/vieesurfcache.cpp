// Small accessors of srs/VIEESurfCache.

#include "vieesurfcache.h"

int VIEESurfCache::DebugVerify()
{
    return 0;
}

int VIEESurfCache::EnableDownloads(int a0)
{
    hold = !a0;
    return 0;
}
