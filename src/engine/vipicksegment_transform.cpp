// VIPickSegment::Init: another line, moved into the space of a matrix. The class is partial.
#include "vimath.h"
#include "vipicksegment.h"

struct VIPickHit {
    float value[4];
};

int VIPickSegment::Init(const VIPickSegment &segment, const VIMatrix44 &m)
{
    VIVect4 from;
    VIVect4 to;
    from = segment.start * m;
    to = segment.end * m;
    start[0] = from[0];
    start[1] = from[1];
    start[2] = from[2];
    end[0] = to[0];
    end[1] = to[1];
    end[2] = to[2];
    m.SubMatrixMul(segment.hitNormal, hitNormal);
    hitNormal.Normalize();
    hitColor = segment.hitColor;
    if (Precalc() < 0)
        return -1;
    hitTime = segment.hitTime;
    hitMaterial = segment.hitMaterial;
    return 0;
}
