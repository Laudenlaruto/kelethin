// Vehicle::addImpulse (unit main/Vehicle), on its own.
#include "vehicle.h"

// Adds the impulse f applied at `at` (relative to the centre) to the velocity and the spin.
void Vehicle::addImpulse(Point3 *f, Point3 *at, int apply)
{
    Point3 n;
    Point3 w;
    Point3 c;
    Point3 *v = &vel;
    float m = invMass;
    v->x += f->x * m;
    v->y += f->y * m;
    v->z += f->z * m;
    c.x = at->y * f->z - at->z * f->y;
    c.y = at->z * f->x - at->x * f->z;
    c.z = at->x * f->y - at->y * f->x;
    n = c;
    matUntransform(&w, &orient, &n);
    Point3 *pw = &w;
    Point3 *i = &invInertia;
    pw->x *= i->x;
    pw->y *= i->y;
    pw->z *= i->z;
    forced = 1;
    Point3 *s = &spin;
    s->x += pw->x;
    s->y += pw->y;
    s->z += pw->z;
}
