// evalHermite3D and evalHermite3DDYDX (main/evalHermite3D), on its own.
#include "math3d.h"
#include "gameobject.h"
#include "vec.h"

// The place at `t` (0 to 1) on the curve from p0 to p1 that sets out along m0 and comes in along m1.
void evalHermite3D(float t, Point3 *p0, Point3 *p1, Point3 *m0, Point3 *m1, Point3 *out)
{
    float t2 = t * t;
    float t3 = t2 * t;
    float h = 2.0f * t3 - 3.0f * t2 + 1.0f;
    Point3 a = *p0 * h;
    h = -2.0f * t3 + 3.0f * t2;
    Point3 b = *p1 * h;
    h = t3 - 2.0f * t2 + t;
    Point3 c = *m0 * h;
    h = t3 - t2;
    Point3 d = *m1 * h;
    out->x = a.x + b.x + c.x + d.x;
    out->y = a.y + b.y + c.y + d.y;
    out->z = a.z + b.z + c.z + d.z;
}

// The way it goes there: its derivative.
void evalHermite3DDYDX(float t, Point3 *p0, Point3 *p1, Point3 *m0, Point3 *m1, Point3 *out)
{
    float t2 = t * t;
    float h = 6.0f * t2 - 6.0f * t;
    Point3 a = *p0 * h;
    h = -6.0f * t2 + 6.0f * t;
    Point3 b = *p1 * h;
    h = 3.0f * t2 - 4.0f * t + 1.0f;
    Point3 c = *m0 * h;
    h = 3.0f * t2 - 2.0f * t;
    Point3 d = *m1 * h;
    out->x = a.x + b.x + c.x + d.x;
    out->y = a.y + b.y + c.y + d.y;
    out->z = a.z + b.z + c.z + d.z;
}
