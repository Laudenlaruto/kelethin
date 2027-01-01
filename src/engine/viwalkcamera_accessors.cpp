// Small members of srs/VIWalkCamera.

#include "viwalkcamera.h"

int VIWalkCamera::SetOrbitPitchAngle(float a0)
{
    last.orbit.y = a0;
    next.orbit.y = a0;
    return 0;
}

int VIWalkCamera::ClearCameraForces()
{
    next.orbitForce.Set(0.0f, 0.0f, 0.0f);
    next.distanceForce = 0.0f;
    return 0;
}
