// srs/VIPlaneD: planes n.p + d = 0 in doubles. The same text as VIPlane's.
#define VIVECT3D_OPERATORS
#include "vimath.h"

// Where the ray org + t dir meets the plane: t and the point; 0 when the ray is parallel to it.
int VIPlaneD::RayIntersection(const VIVect3D &org, const VIVect3D &dir, double &t, VIVect3D &out) const
{
    t = org.x * n.x + org.y * n.y + org.z * n.z + d;
    double denom = dir.x * n.x + dir.y * n.y + dir.z * n.z;
    if (denom != 0.0) {
        t = -t / denom;
        out = dir;
        out *= t;
        out += org;
        return 1;
    }
    t = 0.0;
    out.Set(0.0, 0.0, 0.0);
    return 0;
}

// The plane through a, b and c; 0 when they are in line.
int VIPlaneD::operator()(const VIVect3D &a, const VIVect3D &b, const VIVect3D &c)
{
    VIVect3D e1, e2;
    e1 = b;
    e1 -= a;
    e2 = c;
    e2 -= b;
    n = e2 ^ e1;
    if (n.Normalize()) {
        d = -(n.x * a.x + n.y * a.y + n.z * a.z);
        return 1;
    }
    d = 0.0;
    return 0;
}
