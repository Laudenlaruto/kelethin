// What is computed once for a line: its direction and length.
#include "vimath.h"
#include "vicollide.h"
#include "vipicksegment.h"

int VICollSphere::Precalc()
{
    delta = p1;
    delta -= p0;
    dir = delta;
    length = dir.Magnitude();
    if (length != 0.0f) {
        invLength = 1.0f / length;
        dir *= invLength;
    } else {
        invLength = 0.0f;
    }
    if (radius != 0.0f)
        invRadius = 1.0f / radius;
    else
        invRadius = 0.0f;
    return 0;
}

int VIPickSegment::Precalc()
{
    delta = end;
    delta -= start;
    direction = delta;
    length = direction.Magnitude();
    if (length != 0.0f) {
        inverseLength = 1.0f / length;
        direction *= inverseLength;
    } else {
        inverseLength = 0.0f;
    }
    hitMaterial = -1;
    hitTime = 1.0f;
    return 0;
}
