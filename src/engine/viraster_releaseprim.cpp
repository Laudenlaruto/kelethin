// srs/VIRaster: dropping a reference to a primitive buffer.
#include "vidictionary.h"
#include "viprimbuffer.h"
#include "viraster_class.h"

int VIRaster::ReleasePrimBuffer(int buffer, VIDictionary &dictionary)
{
    VIPool<VIPrimBuffer *> &pool = primBuffers;
    VIPrimBuffer *b = pool[buffer];
    if (--b->users <= 0) {
        if (b->id && dictionary.Remove(*b) < 0)
            return -1;
        b->frame = frame;
        if (releasedPrimBuffers.Add(b) < 0)
            return -1;
        if (pool.Erase(buffer) < 0)
            return -1;
    }
    return 0;
}
