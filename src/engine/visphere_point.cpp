// srs/VISphere: whether a point lies inside.

#include "vimath.h"

int VISphere::PointInSolid(const VIVect3 &p) const
{
    VIVect3 d;
    d = p;
    d -= c;
    int inside = 0;
    if (d.x * d.x + d.y * d.y + d.z * d.z <= r * r)
        inside = 1;
    return inside;
}
