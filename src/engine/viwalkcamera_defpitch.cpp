// VIWalkCamera default orbit pitch.
#include "viwalkcamera.h"

int VIWalkCamera::SetDefOrbitPitchAngle(float a)
{
    orbitPitch = a;
    last.orbit[1] = orbitPitch;
    next.orbit[1] = orbitPitch;
    return 0;
}
