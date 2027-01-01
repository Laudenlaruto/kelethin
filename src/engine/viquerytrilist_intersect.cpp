// VIQueryTriList::Intersect: the part of a triangle that lies in the volume, as triangles.
#define VIPLANE_CTOR
#include "viquerytrilist.h"

static inline float dot(const VIVect3 &a, const VIVect3 &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

int VIQueryTriList::Intersect(int material, const VIVect3 &a, const VIVect3 &b, const VIVect3 &c)
{
    int clipped;
    VIVect3 *out;
    VIVect3 corners[3];
    VIPlane plane;
    if (count == capacity)
        return 0;
    corners[0] = a;
    corners[1] = b;
    corners[2] = c;
    plane(a, b, c);
    if (dot(plane.n, direction) < minimum)
        return 0;
    if (!clipper.Clip(3, corners, 6, planes, clipped, &out))
        return 0;
    for (int i = 2; i < clipped && count < capacity; i++) {
        triangles[count].material = material;
        VIQueryTri &triangle = triangles[count];
        count++;
        triangle.a = out[0];
        triangle.b = out[i - 1];
        triangle.c = out[i];
    }
    return 0;
}
