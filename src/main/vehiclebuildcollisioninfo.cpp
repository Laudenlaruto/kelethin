// Vehicle::buildCollisionInfo (unit main/Vehicle), on its own.
// Exact with inline `min.s`/`max.s` (minF, maxF): retail has the constant first (0x276f6c: min.s f0,f12,f0 with 60.0 in f12),
// where C++ (?:, if, <?) puts it second. The same helper as in camera.cpp. See tools/fakematch_exceptions.txt.
#include "vehicle.h"
#include "gameobject.h"
#include "vec.h"
#include "vecptr.h"

inline float length(const Point3 &v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

static inline int round(float f)
{
    return (int)(f >= 0.0f ? f + 0.5f : f - 0.5f);
}

static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// Shifts the wheels to the centre of the body, builds the four box corners and the unit normals of their edges, then lays out
// the spheres that cover the body.
void Vehicle::buildCollisionInfo()
{
    ::set(&centre, 0.0f, centreY, centreZ);
    for (int i = 0; i < wheelCount; i++)
        wheelOffset[i] -= centre;

    corner[0].x = frontWidth * 0.5f;
    corner[0].y = -frontLength;
    corner[0].z = 0.0f;
    corner[1].x = backWidth * 0.5f;
    corner[1].y = backLength;
    corner[1].z = 0.0f;
    corner[2].x = -backWidth * 0.5f;
    corner[2].y = backLength;
    corner[2].z = 0.0f;
    corner[3].x = -frontWidth * 0.5f;
    corner[3].y = -frontLength;
    corner[3].z = 0.0f;
    Point3 dir;
    Point3 up(0.0f, 0.0f, 1.0f);
    boxRadius = 0.0f;
    int i;
    for (i = 0; i < 4; i++) {
        int next = i != 3 ? i + 1 : 0;
        sub(&dir, &corner[next], &corner[i]);
        dir *= 1.0f / length(dir);
        cross(&edgeDir[i], &dir, &up);
        edgeDir[i] *= 1.0f / length(edgeDir[i]);
        float d = length(corner[i]);
        if (d > boxRadius)
            boxRadius = d;
    }

    float r = (backWidth + frontWidth) * 0.5f * 0.5f;
    sphereCount = round((frontLength + backLength - (r + r)) / (r * 0.5f));
    float step = ((frontLength + backLength) * 0.5f - r - (-(frontLength + backLength) * 0.5f + r)) / (sphereCount - 1);
    for (i = 0; i < sphereCount; i++) {
        float at = -(frontLength + backLength) * 0.5f + r + step * i;
        if (spheres[i])
            delete spheres[i];
        spheres[i] = new (blockAlloc(sizeof(VehicleBodySphere))) VehicleBodySphere(this, at, r);
    }
    radius = minF(60.0f, boxRadius);
    c28 = (unsigned int)radius;
}
