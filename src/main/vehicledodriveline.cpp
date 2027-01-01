// Vehicle::doDriveline (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"

extern "C" double sqrt(double);
extern "C" double acos(double);

extern ParticleDef slideDustParticle;
extern ParticleDef slideDustParticleDark;
extern ParticleDef slideDustParticleBig;
extern ParticleDef slideDustParticleBigDark;
extern ParticleDef lavaGoopParticle;

static inline double dabs(double d)
{
    if (d < 0.0)
        d = -d;
    return d;
}

static inline Point3 operator-(const Point3 &a) { return Point3(-a.x, -a.y, -a.z); }

static inline void normalize(Point3 *v)
{
    float inv = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

#define RAND ((int)eRand())

// The wheels' grip and the way each rolls, the engine's speed from the driven wheels, then the friction and drive force of each wheel with
// its dust and lava particles, and what is left for the engine to speed up.
void Vehicle::doDriveline()
{
    Point3 roll;
    Point3 force;
    Point3 slip;
    int i;
    float f;
    float grip = spec->grip * (3.0f / 26.0f) * this->grip;
    for (i = 0; i < wheelCount; i++) {
        if (wheelLoad[i] != 0.0f) {
            patchLimit[i] = wheelLoad[i] * springs[i]->stiffness * grip;
            Point3 w(wheels[i]->orient.m[0], wheels[i]->orient.m[1], wheels[i]->orient.m[2]);
            float lean = 90.0f - (float)(acos(dabs(dot(groundNormal[i], w))) * 57.2948f);
            f = 0.4f / spec->grip;
            if (lean < leanMin * f)
                lean = 0.0f;
            if (leanMax * f < lean)
                lean = leanMax * f;
            float left = 1.0f - (float)sqrt(lean / (leanMax * f));
            if (left > 1.0f)
                left = 1.0f;
            patchLimit[i] *= left;
            Point3 back(-wheels[i]->orient.m[3], -wheels[i]->orient.m[4], -wheels[i]->orient.m[5]);
            cross(&w, &groundNormal[i], &back);
            normalize(&w);
            cross(&wheelAxis[i], &w, &groundNormal[i]);
            normalize(&wheelAxis[i]);
        } else {
            patchLimit[i] = 0.0f;
            ::set(&wheelAxis[i], 0.0f, 0.0f, 0.0f);
        }
    }

    float wheelRpm = 0.0f;
    float driven = 0.0f;
    for (i = 0; i < wheelCount; i++) {
        if (wheels[i]->driven && wheelLoad[i] != 0.0f) {
            driven += 1.0f;
            wheelRpm += wheels[i]->groundRpm * (spec->ratio / gearRatio);
        }
    }
    if (reverse)
        wheelRpm = -wheelRpm;
    if (driven != 0.0f)
        wheelRpm /= driven;
    else
        wheelRpm = lastRpm;
    if (wheelRpm < 0.0f)
        wheelRpm = 0.0f;
    if (wheelRpm > spec->maxRpm)
        wheelRpm = spec->maxRpm;
    f = wheelRpm - lastRpm;
    rpm += f;
    if (rpm < 0.0f)
        rpm = 0.0f;
    if (rpm > spec->maxRpm)
        rpm = spec->maxRpm;
    lastRpm = wheelRpm;

    doDifferential();
    float torque = torqueFactor * getEngineTorque();
    float given = 0.0f;
    float used = 0.0f;
    for (i = 0; i < wheelCount; i++) {
        if (wheelLoad[i] == 0.0f)
            continue;
        Point3 along(groundNormal[i].x, groundNormal[i].y, groundNormal[i].z);
        along *= dot(groundNormal[i], wheelVelocity[i]);
        slip = wheelVelocity[i] - along;
        roll = wheelAxis[i] * (-(wheels[i]->rpm * wheels[i]->circumference) * (1.0f / 60.0f));
        force = -(slip + roll) * patchLimit[i];
        if (wheels[i]->driven) {
            f = torque / drivenWheels;
            if (reverse)
                f = -f;
            given += f;
            force += wheelAxis[i] * (f * (spec->ratio / gearRatio) * (1.0f / wheels[i]->wheelRadius));
        }
        patchLimit[i] *= scalePatchLimit(i, &force);
        if (wheels[i]->inWater)
            patchLimit[i] *= slideFactor;
        float length = sqrtf(dot(force, force));
        if (length > patchLimit[i]) {
            Point3 dir = force * (1.0f / patchLimit[i]);
            Point3 at = contact[i];
            normalize(&force);
            force *= patchLimit[i];
            if (!wheels[i]->inWater) {
                dir *= -0.25f;
                at.x += (int)(RAND % 12u) - 6;
                at.y += (int)(RAND % 12u) - 6;
                at.z += (int)(RAND % 12u) - 6;
                if (length > patchLimit[i] * 8.0f) {
                    if ((unsigned short)(eRand() & 1))
                        P_AddParticle(&slideDustParticleBigDark, &at, &dir, 0.0f);
                    else
                        P_AddParticle(&slideDustParticleBig, &at, &dir, 0.0f);
                } else {
                    if ((unsigned short)(eRand() & 1))
                        P_AddParticle(&slideDustParticleDark, &at, &dir, 0.0f);
                    else
                        P_AddParticle(&slideDustParticle, &at, &dir, 0.0f);
                }
            }
        }
        if (wheels[i]->inWater && throttle > 0.25f && (i == 1 || i == 2)) {
            f = rpm * 0.005f;
            if (reverse)
                f = -f;
            for (int n = 0; n < 3; n++) {
                Point3 vel;
                ::set(&vel, wheels[i]->orient.m[3] * f, wheels[i]->orient.m[4] * f, wheels[i]->orient.m[5] * f);
                vel.x += (RAND * (1.0f / 65536.0f) * 2.0f - 1.0f) * 10.0f;
                vel.y += (RAND * (1.0f / 65536.0f) * 2.0f - 1.0f) * 10.0f;
                vel.z = RAND * (1.0f / 65536.0f) * 20.0f + 10.0f;
                float side = (RAND * (1.0f / 65536.0f) - 0.5f) * 2.0f * 12.0f;
                float up = RAND * (1.0f / 65536.0f) * 12.0f;
                Point3 at = contact[i];
                Point3 step;
                ::set(&step, orient.m[3] * side, orient.m[4] * side, orient.m[5] * side);
                at += step;
                Point3 rise;
                ::set(&rise, orient.m[6] * up, orient.m[7] * up, orient.m[8] * up);
                at += rise;
                P_AddParticle(&lavaGoopParticle, &at, &vel, 0.0f);
            }
        }
        if (wheels[i]->driven)
            used += dot(force, wheelAxis[i]) / (spec->ratio / gearRatio) / (1.0f / wheels[i]->wheelRadius);
        accumForceAndTorque(&local[i], &force, 0);
    }

    float before = rpm;
    float change = (given - used) / (engineInertia * drivenWheels) * 150.0f * (1.0f / 60.0f);
    if (reverse)
        rpm -= change;
    else
        rpm += change;
    if (used != 0.0f) {
        if (change > 1.0f && before < wheelRpm && rpm > wheelRpm)
            rpm = wheelRpm;
        if (change < -1.0f && rpm < wheelRpm)
            rpm = wheelRpm;
    }
    if (rpm < 0.0f)
        rpm = 0.0f;
    if (rpm > spec->maxRpm)
        rpm = spec->maxRpm;
}
