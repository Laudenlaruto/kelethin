// VIPickSegment: a line to pick things with.

#define VIVECT3_COPY
#include "vimath.h"
#include "vipicksegment.h"

int VIPickSegment::Init(const VIVect3 &from, const VIVect3 &to)
{
    start = from;
    end = to;
    hitNormal.Set(0.0f, 0.0f, 0.0f);
    hitColor.Set(0.0f, 0.0f, 0.0f, 1.0f);
    return Precalc() < 0 ? -1 : 0;
}

VIVect3 VIPickSegment::GetHitNormal()
{
    return hitNormal;
}
