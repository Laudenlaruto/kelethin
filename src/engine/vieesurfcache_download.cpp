// VIEESurfCache::Download.

#include "vieesurfcache.h"

class VISurface;
struct _sceDmaTag;

int VIEESurfCache::Download(VISurface &surface, VIEESurfCacheInfo &info, _sceDmaTag **tag)
{
    if (ConstructDMAPacket(surface, info, tag) < 0) {
        return -1;
    }
    info.key = Key[0]++;
    downloads++;
    return 0;
}
