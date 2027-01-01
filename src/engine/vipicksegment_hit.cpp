// VIPickSegment hit point.

#include "vimath.h"
#include "vipicksegment.h"

VIVect3 VIPickSegment::GetHitPoint()
{
    VIVect3 way = delta * hitTime;
    return VIVect3(way.x + start.x, way.y + start.y, way.z + start.z);
}
