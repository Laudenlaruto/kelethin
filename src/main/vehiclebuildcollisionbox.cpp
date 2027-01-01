// Vehicle::buildCollisionBox (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"

static inline void normalizeXY(Point3 *v)
{
    float inv = 1.0f / sqrtf(v->x * v->x + v->y * v->y);
    v->x *= inv;
    v->y *= inv;
}

inline float length(const Point3 &v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

// Places the four corners of the collision box in the world, and the four directions of its edges.
void Vehicle::buildCollisionBox()
{
    Point3 flat[4];
    Matrix33 axis;
    for (int i = 0; i < 3; i++) {
        ::set(&flat[i], orient.m[i * 3], orient.m[i * 3 + 1], 0.0f);
        normalizeXY(&flat[i]);
        axis.m[i * 3] = flat[i].x;
        axis.m[i * 3 + 1] = flat[i].y;
        axis.m[i * 3 + 2] = 0.0f;
    }
    for (int i = 0; i < 4; i++) {
        floorBox[i].x = axis.m[0] * corner[i].x + axis.m[3] * corner[i].y + axis.m[6] * corner[i].z;
        floorBox[i].y = axis.m[1] * corner[i].x + axis.m[4] * corner[i].y + axis.m[7] * corner[i].z;
        floorBox[i].z = 0.0f;
        floorBox[i] += pos;
        matTransform(&topBox[i], &orient, &edgeDir[i]);
        topBox[i].z = 0.0f;
        topBox[i] *= 1.0f / length(topBox[i]);
    }
}
