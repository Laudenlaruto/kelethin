// srs/VIRaster: adding an empty surface.

#include "vicontainers.h"
#include "visurface.h"
#include "viraster_class.h"

int VIRaster::CreateSurface(int reference)
{
    VISurface *s = new (operator new(sizeof(VISurface))) VISurface;
    if (!s)
        return -1;
    int index = surfaces.Add(s);
    if (index < 0)
        return -1;
    if (reference)
        s->users++;
    s->index = index;
    return index;
}
