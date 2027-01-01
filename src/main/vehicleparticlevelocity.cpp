// Vehicle::getParticleVelocity (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"

// Velocity of the point `at` on the body: the linear part plus the spin crossed with the offset from the centre (in metres).
Point3 Vehicle::getParticleVelocity(Point3 *at)
{
    Point3 d;
    ::set(&d, (at->x - pos.x) * 0.025641025f, (at->y - pos.y) * 0.025641025f, (at->z - pos.z) * 0.025641025f);
    Point3 r;
    matTransform(&r, &orient, &spin);
    Point3 s;
    cross(&s, &r, &d);
    return s + vel;
}
