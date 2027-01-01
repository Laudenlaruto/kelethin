// srs/VIPlaneD: the point of the plane nearest p. The same text as VIPlane's.
#define VIVECT3D_OPERATORS
#include "vimath.h"

VIVect3D VIPlaneD::Project(const VIVect3D &p) const
{
    double x = n.x;
    double y = n.y;
    double z = n.z;
    double t = -(p.x * x + p.y * y + p.z * z + d);
    return VIVect3D(x * t, y * t, z * t) + p;
}
