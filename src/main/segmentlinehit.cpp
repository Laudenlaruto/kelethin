// segmentLineHit (main/evalHermite3D), on its own.
#include "math3d.h"
#include "gameobject.h"
#include "vec.h"

inline float dot(const Point3 &a, float x, float y, float z) { return a.x * x + a.y * y + a.z * z; }

// Whether the way from `from` to `to` goes in through the plane that stands on `dir` at `a`, between `a` and `b` (a quarter
// more counts too); `hit` is where.
int segmentLineHit(Point3 *a, Point3 *b, Point3 *dir, Point3 *to, Point3 *from, Point3 *hit)
{
    Point3 way = *to - *from;
    if (dot(way, *dir) >= 0.0f)
        return 0;
    Point3 off = *a - *from;
    float high = dot(off, *dir);
    float fall = dot(way, *dir);
    if (fall > 0.0f && fall < 0.01f)
        fall = 0.01f;
    if (fall < 0.0f && fall > -0.01f)
        fall = -0.01f;
    float t = high / fall;
    if (t < 0.0f || t > 1.0f)
        return 0;
    hit->x = from->x + way.x * t;
    hit->y = from->y + way.y * t;
    hit->z = from->z + way.z * t;
    Point3 line = *a - *b;
    float len = sqrtf(dot(line, line));
    line *= 1.0f / len;
    float along = dot(line, hit->x - b->x, hit->y - b->y, hit->z - b->z);
    if (along < -0.25f || along > len + 0.25f)
        return 0;
    return 1;
}
