// srs/VIRaster: adding an empty primitive buffer.

#include "vicontainers.h"
#include "viprimbuffer.h"
#include "viraster_class.h"

int VIRaster::CreatePrimBuffer(int reference)
{
    VIPrimBuffer *b = new (operator new(sizeof(VIPrimBuffer))) VIPrimBuffer;
    if (!b)
        return -1;
    int index = primBuffers.Add(b);
    if (index < 0)
        return -1;
    if (reference)
        b->users++;
    return index;
}
