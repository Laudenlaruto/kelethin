// srs/VICollide: collision buffer release.

#include "vicollide.h"
#include "vicontainers.h"

int VICollide::ReleaseCollBuffer(int i)
{
    VICollBuffer *b = buffers[i];
    if (--b->users <= 0) {
        if (buffers.Erase(i) < 0)
            return -1;
        delete b;
    }
    return 0;
}
