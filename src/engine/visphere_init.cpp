// srs/VISphere: the sphere around a box and round three points.
#define VISPHERE_POINTS
#include "vimath.h"

int VISphere::Init(const VIBBox &box)
{
    c = box.min;
    c += box.max;
    c *= 0.5f;
    VIVect3 d; d = box.max; d -= c; r = d.Magnitude();
    return 0;
}

static inline float Squares(const VIVect3 &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

static inline float DistanceSquared(VIVect3 &d, const VIVect3 &a, const VIVect3 &b)
{
    d = a;
    d -= b;
    return Squares(d);
}

static inline float Greater(float a, float b)
{
    if (a < b)
        return b;
    return a;
}
int VISphere::Init(const VIVect3 &a, const VIVect3 &b, const VIVect3 &c3)
{
    VIVect3 d;
    c = a;
    c += b;
    c += c3;
    c *= 1.0f / 3.0f;
    float squares = DistanceSquared(d, c, a);
    float other = DistanceSquared(d, c, b);
    squares = Greater(squares, other);
    other = DistanceSquared(d, c, c3);
    squares = Greater(squares, other);
    r = sqrtf(squares);
    return 0;
}
