// srs/VIPlane: planes n.p + d = 0.
#include "vimath.h"

// Where the ray org + t dir meets the plane: t and the point; 0 when the ray is parallel to it.
int VIPlane::RayIntersection(const VIVect3 &org, const VIVect3 &dir, float &t, VIVect3 &out) const
{
    t = org.x * n.x + org.y * n.y + org.z * n.z + d;
    float denom = dir.x * n.x + dir.y * n.y + dir.z * n.z;
    if (denom != 0.0f) {
        t = -t / denom;
        out = dir;
        out *= t;
        out += org;
        return 1;
    }
    t = 0.0f;
    out.Set(0.0f, 0.0f, 0.0f);
    return 0;
}

// Where the segment a-b crosses the plane: t along it and the point; 0 when both ends are as far from it.
int VIPlane::LineIntersection(const VIVect3 &a, const VIVect3 &b, float &t, VIVect3 &out) const
{
    float da = a.x * n.x + a.y * n.y + a.z * n.z + d;
    float db = b.x * n.x + b.y * n.y + b.z * n.z + d;
    if (da != db) {
        t = da / (da - db);
        out = b;
        out -= a;
        out *= t;
        out += a;
        return 1;
    }
    t = 0.0f;
    out.Set(t, t, t);
    return 0;
}

// The plane through a, b and c; 0 when they are in line.
int VIPlane::operator()(const VIVect3 &a, const VIVect3 &b, const VIVect3 &c)
{
    VIVect3 e1, e2;
    e1 = b;
    e1 -= a;
    e2 = c;
    e2 -= b;
    n = e2 ^ e1;
    if (n.Normalize()) {
        d = -(n.x * a.x + n.y * a.y + n.z * a.z);
        return 1;
    }
    d = 0.0f;
    return 0;
}

VIPlane &VIPlane::operator=(const VIPlaneD &p)
{
    n = p.n;
    d = p.d;
    return *this;
}
