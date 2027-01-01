// Vehicle::accumForceAndTorque (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"

inline void Cross(Point3 &out, const Point3 &a, const Point3 &b)
{
    Point3 t;
    t.x = a.y * b.z - a.z * b.y;
    t.y = a.z * b.x - a.x * b.z;
    t.z = a.x * b.y - a.y * b.x;
    out = t;
}

// Adds a force applied at `ofs` (in world units) to one of the two force/torque accumulators.
void Vehicle::accumForceAndTorque(Point3 *ofs, Point3 *force, int second)
{
    Point3 v;
    Point3 w;
    Point3 r;

    r = *ofs * 0.025641025f;
    matUntransform(&v, &orient, force);
    Cross(w, r, v);

    if (second) {
        guessForce += *force;
        guessTorque += w;
    } else {
        forceAcc += *force;
        torqueAcc += w;
    }
}
