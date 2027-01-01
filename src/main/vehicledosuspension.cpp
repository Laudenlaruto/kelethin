// Vehicle::doSuspension (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"

static inline void clear(Point3 *v)
{
    v->z = v->y = v->x = 0.0f;
}

// Three small ones, defined here as inline because doSuspension has them inlined; stubs13.cpp has them as functions of their own.
inline void Vehicle::startGuessForce()
{
    savedVel = vel;
    savedSpin = spin;
    savedPos = pos;
    savedQuat = quat;
    clear(&guessForce);
    clear(&guessTorque);
}

inline void Vehicle::stopGuessForce()
{
    getNewRotAndPos(&guessForce, &guessTorque, 1.0f / 60.0f, 0, 1);
    trialPos = pos;
    trialOrient = orient;
    vel = savedVel;
    spin = savedSpin;
    pos = savedPos;
    quat = savedQuat;
    quatToMat(&orient, &quat);
}

inline void Vehicle::queryGuessPosition(Point3 *out, Point3 *local)
{
    matTransform(out, &trialOrient, local);
    add(out, &trialPos);
}

// Computes each wheel's spring force, takes a trial step to see where the wheels end up, then applies the corrected forces.
void Vehicle::doSuspension()
{
    float spring[8];
    float next[8];
    Point3 t;
    Point3 w;
    Point3 r;
    Point3 up;
    int i;
    startGuessForce();
    for (i = 0; i < wheelCount; i++) {
        float x = wheelLoad[i];
        if (x != 0.0f) {
            WheelSpring *s_ = springs[i];
            spring[i] = x * -s_->stiffness;
            if (!forced) {
                float d = x - prevLoad[i];
                float k = s_->damping;
                if (x < prevLoad[i])
                    k *= s_->rebound;
                spring[i] = spring[i] + d * 60.0f * -k;
            }
            scaled(&t, &down, spring[i]);
            accumForceAndTorque(&local[i], &t, 1);
        } else {
            spring[i] = 0.0f;
        }
    }
    stopGuessForce();
    ::set(&up, -trialOrient.m[6], -trialOrient.m[7], -trialOrient.m[8]);
    for (i = 0; i < wheelCount; i++) {
        if (spring[i] != 0.0f) {
            queryGuessPosition(&w, &local[i]);
            sub(&r, &w, &contact[i]);
            next[i] = wheelLoad[i] + dot(up, r) / (springs[i]->travel * 39.0f);
        } else {
            next[i] = 0.0f;
        }
    }
    for (i = 0; i < wheelCount; i++) {
        if (wheelLoad[i] != 0.0f || next[i] != 0.0f) {
            WheelSpring *s_ = springs[i];
            float s = next[i] * -s_->stiffness;
            if (!forced) {
                float speed = (next[i] - prevLoad[i]) * 60.0f;
                float k = s_->damping;
                if (next[i] < prevLoad[i])
                    k *= s_->rebound;
                s = s + speed * -k;
            }
            scaled(&t, &down, (s + spring[i]) * 0.5f);
            accumForceAndTorque(&local[i], &t, 0);
        }
    }
}
