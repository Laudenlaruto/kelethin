// srs/VIVect2.

#include "vimath.h"

float VIVect2::DistanceSquared(const VIVect2 &v) const
{
    VIVect2 d = *this - v;
    return d.x * d.x + d.y * d.y;
}
