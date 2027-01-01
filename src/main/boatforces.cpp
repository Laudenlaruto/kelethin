// Boat::doMyUniqueForces (unit main/Boat), on its own.
#include "boat.h"
#include "vec.h"
#include "insphere.h"

// A copy of a, scaled.
static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

int Boat::doMyUniqueForces()
{
    Point3 force;
    Point3 ofs(0.0f, 191.0f, 0.0f);
    Matrix33 m = orient;
    matRot(&m, 2, (short)(steer / 180.0f * 32767.0f));
    force.x = -m.m[3] * (throttle * 1216.0f);
    force.y = -m.m[4] * (throttle * 1216.0f);
    force.z = -m.m[5] * (throttle * 1216.0f);
    accumForceAndTorque(&ofs, &force, 0);
    if (throttle != 0.0f && !(frameNm & 3)) {
        Point3 d = times(randomPoint(this), 60.0f);
        d.z = 0.0f;
        worldPerturbWater(world, pos + d, 400.0f, 24.0f);
    }
    return 1;
}
