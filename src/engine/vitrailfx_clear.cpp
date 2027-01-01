// Small members of srs/VITrailFx.

#define VILIST_INLINE
#include "vilist.h"
#include "vitrailfx.h"

int VITrailFx::Clear()
{
    if (pool) {
        delete[] pool;
        pool = 0;
    }
    segments.Init();
    unused.Init();
    return 0;
}
