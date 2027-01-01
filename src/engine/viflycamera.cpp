// Small accessors of srs/VIFlyCamera.
#include "viflycamera.h"
class VIScene;

int VIFlyCamera::MoveCamera(VIScene & a0)
{
    return 0;
}

int VIFlyCamera::FreeLook(float a0, float a1)
{
    next.angles[0] += a0;
    next.angles[1] += a1;
    return 0;
}

int VIFlyCamera::ClearCameraForces()
{
    next.force.Set(0.0f, 0.0f, 0.0f);
    next.turnForce.Set(0.0f, 0.0f, 0.0f);
    return 0;
}
