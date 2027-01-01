// Vehicle::dualImpulse (unit main/Vehicle), on its own.
// The maximum is the helper of Camera::DisableZooming, called with the 0.0 second (0x2729b0, 0x272ab0): the reload of rb.x stays behind
// the first one, as after inline assembly. See tools/fakematch_exceptions.txt.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"

static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// Applies equal and opposite impulses along the normal to two colliding vehicles. Returns 0 if they are already separating.
int Vehicle::dualImpulse(Vehicle *a, Vehicle *b, Point3 *at, Point3 *normal)
{
    Point3 va;
    Point3 vb;
    Point3 t;
    Point3 u;
    Point3 ra;
    Point3 rb;
    Point3 imp;
    Point3 rel;
    va = a->getParticleVelocity(at);
    vb = b->getParticleVelocity(at);
    va.z = vb.z = 0.0f;
    sub(&rel, &va, &vb);
    float k = (a->forced || b->forced) ? -2.0f : -1.5f;
    scaled(&t, &rel, k);
    float d = dot(t, *normal);
    if (d < 0.0f)
        return 0;

    sub(&ra, at, &a->pos);
    ra.x *= 1.0f / 39.0f;
    ra.y *= 1.0f / 39.0f;
    ra.z = 0.0f;
    cross(&t, &ra, normal);
    matTransform(&u, &a->orient, &a->invInertia);
    scale(&t, &u);
    cross(&u, &t, &ra);
    float da = maxF(dot(u, *normal), 0.0f);

    sub(&rb, at, &b->pos);
    rb.x *= 1.0f / 39.0f;
    rb.y *= 1.0f / 39.0f;
    rb.z = 0.0f;
    cross(&t, &rb, normal);
    matTransform(&u, &b->orient, &b->invInertia);
    scale(&t, &u);
    cross(&u, &t, &rb);
    float db = maxF(dot(u, *normal), 0.0f);

    float f = d / (a->invMass + b->invMass + da + db);
    a->backupJustForces();
    b->backupJustForces();
    float push;                 // three factors that were all tuned to 1: retail loads each
    if (a->locked && !b->locked)
        push = 1.0f;
    else if (!a->locked && b->locked)
        push = 1.0f;
    else
        push = 1.0f;
    scaled(&imp, normal, f * push);
    a->addImpulse(&imp, &ra, 0);
    scaled(&imp, normal, -f);
    b->addImpulse(&imp, &rb, 0);
    return 1;
}
