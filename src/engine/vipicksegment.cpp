// Small accessors of srs/VIPickSegment.

#include "vipicksegment.h"

float VIPickSegment::GetHitTime()
{
    return hitTime;
}

ptrint VIPickSegment::GetHitMaterial()
{
    return hitMaterial;
}

VIColor32F &VIPickSegment::GetHitColor()
{
    return hitColor;
}

float VIPickSegment::GetHitDistance()
{
    return hitTime * length;
}
