// srs/VIPlane: projection of a point.
#include "vimath.h"

VIVect3 VIPlane::Project(const VIVect3 &p) const
{
    float x = n.x, y = n.y; float t = -(p.x * x + p.y * y + p.z * n.z + d);
    return n * t + p;
}
