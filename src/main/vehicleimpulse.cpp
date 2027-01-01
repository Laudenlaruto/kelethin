// Vehicle::impulse (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"

// Applies the impulse of a hit at `at` with the given normal, bouncing by `bounce`. Returns 0 if the bodies were separating.
int Vehicle::impulse(Point3 *at, Point3 *vel, Point3 *normal, float bounce, int keepBackup, int flat)
{
    Point3 n;
    Point3 a;
    Point3 r;
    Point3 out;
    float k = -(bounce + 1.0f);
    n.x = normal->x * k;
    n.y = normal->y * k;
    n.z = normal->z * k;
    if (flat)
        n.z = 0.0f;
    float d = dot(n, *vel);
    if (d < 0.0f)
        return 0;
    sub(&r, at, &pos);
    r.x *= 1.0f / 39.0f;
    r.y *= 1.0f / 39.0f;
    if (flat)
        r.z = 0.0f;
    else
        r.z *= 1.0f / 39.0f;
    cross(&n, &r, vel);
    matUntransform(&a, &orient, &n);
    scale(&a, &invInertia);
    matTransform(&n, &orient, &a);
    cross(&a, &n, &r);
    float s = d / (invMass + dot(a, *vel));
    scaled(&out, vel, s);
    if (!keepBackup)
        backup();
    addImpulse(&out, &r, 1);
    return 1;
}
