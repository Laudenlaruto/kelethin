// srs/VICollide: releasing every collision buffer.

#include "vicontainers.h"
#include "vicollide.h"

class VICollBuffer;

int VICollide::Clear()
{
    VIPool<VICollBuffer *> &pool = buffers;
    for (int i = pool.Begin(); i != pool.End(); i = pool.Begin()) {
        if (ReleaseCollBuffer(i) < 0)
            return -1;
    }
    if (pool.Clear() < 0)
        return -1;
    return 0;
}
