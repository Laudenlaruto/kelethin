// Small accessors of srs/VIRaster_2.
#include "viraster_class.h"

class VIBBox;
class VIColor32F;

const VIColor32F &VIRaster::GetClearColor() const
{
    return clearColor;
}

int VIRaster::BeginLines()
{
    return -1;
}

int VIRaster::EndLines()
{
    return -1;
}

int VIRaster::DrawBBox(VIBBox const & a0, VIColor32F const & a1)
{
    return -1;
}

long VIRaster::GetTime()
{
    return time;
}

int VIRaster::MaxDirLights()
{
    return 0;
}

int VIRaster::MaxPointLights()
{
    return 1;
}

void VIRaster::EnableTessellation(int a0)
{
    tessellate = a0;
}

int VIRaster::SPRBuffer()
{
    return spr;
}

void VIRaster::SetClipAndLight(int a0)
{
    pointLit = a0;
}
