// srs/VIWalkCamera: Halt and OrbitRight.
#include "../ptrint.h"
#include "viwalkcamera.h"

int VIWalkCamera::Halt()
{
    before.force.Set(0.0f, 0.0f, 0.0f);
    before.speed.Set(0.0f, 0.0f, 0.0f);
    before.turnForce.Set(0.0f, 0.0f, 0.0f);
    before.turnSpeed.Set(0.0f, 0.0f, 0.0f);
    last.orbitForce.Set(0.0f, 0.0f, 0.0f);
    last.orbitSpeed.Set(0.0f, 0.0f, 0.0f);
    last.distanceSpeed = last.distanceForce = 0.0f;
    now.force.Set(0.0f, 0.0f, 0.0f);
    now.speed.Set(0.0f, 0.0f, 0.0f);
    now.turnForce.Set(0.0f, 0.0f, 0.0f);
    now.turnSpeed.Set(0.0f, 0.0f, 0.0f);
    next.orbitForce.Set(0.0f, 0.0f, 0.0f);
    next.orbitSpeed.Set(0.0f, 0.0f, 0.0f);
    next.distanceSpeed = next.distanceForce = 0.0f;
    return 0;
}

int VIWalkCamera::OrbitRight(float amount)
{
    VIVect3 delta;
    VIVect3 axis;
    if (mode == 1 || mode == 3) {
        amount = GREATER(amount, -1.0f);
        amount = LESSER(amount, 1.0f);
        axis.Set(1.0f, 0.0f, 0.0f);
        delta.AddScaled(axis, orbitPower);
        next.orbitForce.AddScaled(delta, amount);
    }
    return 0;
}
