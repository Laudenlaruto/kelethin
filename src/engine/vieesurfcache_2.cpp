// srs/VIEESurfCache.

#include "vieesurfcache.h"

int VIEESurfCache::Log2(int value)
{
    int log = 0;
    while (value > 0) {
        value >>= 1;
        log++;
    }
    return log;
}
