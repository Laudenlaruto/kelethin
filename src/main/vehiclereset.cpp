// Vehicle::Reset (unit main/Vehicle), on its own.
#include "vehicle.h"

extern int frameNm;

void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void matToQuaternion(Quat *q, Matrix34 *m);

static inline void set(Point3 &p, float x, float y, float z)
{
    p.x = x;
    p.y = y;
    p.z = z;
}

// Puts the vehicle back at its start: still, facing its start heading, wheels reset, tuned from its spec.
void Vehicle::Reset(int kind)
{
    refreshSettings();
    spec = &allVehicleSpecs[kind];
    pos = startPos;
    ::set(vel, 0.0f, 0.0f, 0.0f);
    ::set(spin, 0.0f, 0.0f, 0.0f);
    lastFrame = frameNm;
    reverse = 0;
    f404 = 0;
    speedTarget = 0.0f;
    scriptSteer = 0.0f;
    scriptGas = 0;
    Matrix34 m;
    matMakeTransYaw(&m, pos, startHeading + 0x4000);
    matToQuaternion(&quat, &m);
    quatToMat(&orient, &quat);
    for (int i = 0; i < wheelCount; i++) {
        wheelLoad[i] = prevLoad[i] = 0.0f;
    }
    rpm = 0.0f;
    throttle = rpm;
    brake = rpm;
    steer = rpm;
    drivenShare = 1.0f / drivenWheels;
    waiting = 0;
    engineInertia = spec->inertia * 0.08f;
    helpPending = 0;
    boardDelay = rpm;
    lastStick = rpm;
    gasTimer = 0;
    hitTimer = 0;
    steerTimer = 0;
    int first = -1;
    for (int i = 0; i < wheelCount; i++) {
        wheels[i]->Reset();
        if (wheels[i]->driven && first == -1)
            first = i;
    }
    if (first != -1)
        topSpeed = spec->maxRpm / (spec->ratio / gearRatio) * (1.0f / 60.0f) * wheels[first]->circumference;
}
