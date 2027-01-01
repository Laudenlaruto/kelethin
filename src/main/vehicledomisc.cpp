// Vehicle::doMisc (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"

extern ParticleDef lavaSteamParticle;
extern Point3 nullp;
extern int frameNm;

static inline float randf(GameObject *o) { return (int)o->eRand() * (1.0f / 65536.0f); }

// A random point not further than 1 from the origin.
static inline void randomInSphere(GameObject *o, Point3 *r)
{
    do {
        r->x = randf(o) * 2.0f - 1.0f;
        r->y = randf(o) * 2.0f - 1.0f;
        r->z = randf(o) * 2.0f - 1.0f;
    } while (dot(*r, *r) > 1.0f);
}

// Applies gravity, the wheel forces and the seat loads, then spawns the lava steam particles.
void Vehicle::doMisc()
{
    Point3 force;
    Point3 at;
    Point3 local2;
    Point3 vel;
    Point3 rnd;
    Point3 pv;
    if (!(floats & 1)) {
        force.x = 0.0f;
        force.y = 0.0f;
        force.z = mass * -10.0f;
        accumForceAndTorque(&nullp, &force, 0);
    }
    if (!forced) {
        for (int i = 0; i < wheelCount; i++) {
            if (wheels[i]->inWater)
                scaled(&force, &wheelVelocity[i], slideDrag * (1.0f / 39.0f) * mass);
            else
                scaled(&force, &wheelVelocity[i], drag * (1.0f / 39.0f) * mass);
            accumForceAndTorque(&local[i], &force, 0);
        }
    }
    for (int i = 0; i < seatCount; i++) {
        if (seatLoad[i]) {
            getSeatPosition(i, &at);
            matUntransform(&local2, &orient, &at);
            force.x = 0.0f;
            force.y = 0.0f;
            force.z = -seatLoad[i] * (3500.0f / 2.2f);
            accumForceAndTorque(&local2, &force, 0);
            seatLoad[i] = 0;
        }
    }
    if (!stackCount)
        return;
    if (driver == -1 && !locked)
        return;
    int on = 0;
    float rate = 0.0f;
    if (throttle == 1.0f) {
        on = 1;
        rate = randf(this) * 50.0f + 10.0f;
    } else if (throttle == 0.0f && frameNm % 7 == 0) {
        on = 1;
        rate = randf(this) * 25.0f + 5.0f;
    }
    for (int i = 0; i < stackCount; i++) {
        if (!on || frameNm % stackCount != i)
            continue;
        matTransform(&at, &orient, &stacks[i].at);
        at += pos;
        matTransform(&vel, &orient, &stacks[i].dir);
        vel *= rate;
        randomInSphere(this, &rnd);
        rnd *= 4.0f;
        vel += rnd;
        pv = getParticleVelocity(&at);
        vel += pv;
        P_AddParticle(&lavaSteamParticle, &at, &vel, 0.0f);
    }
}
