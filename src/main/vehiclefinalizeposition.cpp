// Vehicle::finalizePosition (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"

extern int frameNm;

inline float length(const Point3 &v) { return __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

// Puts the wheels in the world, casts a ray down from each, bounces the body off the ground it hits and records each wheel's load
// and velocity. Returns 1 if an impulse was applied at once, else 0.
int Vehicle::finalizePosition()
{
    Point3 rel;
    Point3 hit;
    Point3 v;
    for (int i = 0; i < wheelCount; i++) {
        matTransform(&wheelPos[i], &orient, &wheelOffset[i]);
        wheelPos[i] += pos;
    }
    down.x = -orient.m[6];
    down.y = -orient.m[7];
    down.z = -orient.m[8];
    objectUpdateInGrid(this);
    int i;
    for (i = 0; i < wheelCount; i++) {
        float r = rayHit(&wheelPos[i], &down, springs[i]->travel * 39.0f, &hit);
        int found = r != -9999.0f;
        prevLoad[i] = wheelLoad[i];
        wheelLoad[i] = 0.0f;
        if (found) {
            if (r < 1.0f) {
                if (r < wheelLoad[i]) {
                    r = wheelLoad[i];
                    v = getParticleVelocity(&wheelPos[i]);
                    if (impulse(&wheelPos[i], &hit, &v, 0.5f, 0, 0))
                        return 1;
                }
                wheelLoad[i] = 1.0f - r;
                groundNormal[i].x = hit.x;
                groundNormal[i].y = hit.y;
                groundNormal[i].z = hit.z;
            }
        }
    }
    for (i = 0; i < wheelCount; i++) {
        contact[i] = wheelPos[i] + down * (1.0f - wheelLoad[i]) * (springs[i]->travel * 39.0f);
        rel = contact[i] - pos;
        matUntransform(&local[i], &orient, &rel);
        wheelVelocity[i] = getParticleVelocity(&contact[i]);
        wheels[i]->FinalizePosition();
    }
    resolveCreatureCollisions();
    speed = length(vel);
    if (speed < 0.0f)
        speed = 0.0f;
    lastFrame = frameNm;
    return 0;
}
