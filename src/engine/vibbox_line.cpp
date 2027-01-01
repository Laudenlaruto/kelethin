// VIBBox: does the line from p to q touch the box? It is cut at the planes of the sides, one after the other.
#define VIPLANE_CTOR
#include "vimath.h"

int VIBBox::Intersects(const VIVect3 &p, const VIVect3 &q) const
{
    float t;                    // the place on the line, 0 to 1
    VIVect3 from;
    VIVect3 to;
    VIVect3 hit;
    VIPlane plane;
    if (p.x > max[0] && q.x > max[0])
        return 0;
    if (p.y > max[1] && q.y > max[1])
        return 0;
    if (p.z > max[2] && q.z > max[2])
        return 0;
    if (p.x < min.x && q.x < min.x)
        return 0;
    if (p.y < min.y && q.y < min.y)
        return 0;
    if (p.z < min.z && q.z < min.z)
        return 0;
    from[0] = p[0];
    from[1] = p[1];
    from[2] = p[2];
    to[0] = q[0];
    to[1] = q[1];
    to[2] = q[2];
    int i;
    for (i = 0; i < 3; i++) {
        plane.n.Set(0.0f, 0.0f, 0.0f);
        plane.n[i] = -1.0f;
        plane.d = min[i];
        if (plane.LineIntersection(from, to, t, hit) && t >= 0.0f && t <= 1.0f) {
            if (from[i] < min[i])
                from = hit;
            else
                to = hit;
        }
        if (from[i] < min[i] && to[i] < min[i])
            return 0;
    }
    for (i = 0; i < 3; i++) {
        plane.n.Set(0.0f, 0.0f, 0.0f);
        plane.n[i] = 1.0f;
        plane.d = -max[i];
        if (plane.LineIntersection(from, to, t, hit) && t >= 0.0f && t <= 1.0f) {
            if (from[i] > max[i])
                from = hit;
            else
                to = hit;
        }
        if (from[i] > max[i] && to[i] > max[i])
            return 0;
    }
    return 1;
}
