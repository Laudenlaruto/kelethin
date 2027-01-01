#include "vehicle.h"

static inline void scale(Point3 *out, Point3 *v, float k)
{
    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
}

static inline void sub(Point3 *a, Point3 *b)
{
    a->x -= b->x;
    a->y -= b->y;
    a->z -= b->z;
}

// Takes back what the accumulated force and torque did to position and spin, once, and clears them.
// Undoes the last step's push: takes the force and torque of the step back out of the position and the spin, and clears them.
void Vehicle::backupJustForces()
{
    if (!backedUp) {
        Point3 d, f;
        scale(&f, &forceAcc, invMass);
        scale(&d, &f, 0.016666666f);
        sub(&vel, &d);
        float tx = torqueAcc.x * invInertia.x * 0.016666666f;
        float ty = torqueAcc.y * invInertia.y * 0.016666666f;
        float tz = torqueAcc.z * invInertia.z * 0.016666666f;
        forceAcc.z = torqueAcc.z = 0;
        torqueAcc.y = 0;
        torqueAcc.x = 0;
        spin.x -= tx;
        spin.y -= ty;
        spin.z -= tz;
        forceAcc.y = 0;
        forceAcc.x = 0;
        backedUp = 1;
    }
}
