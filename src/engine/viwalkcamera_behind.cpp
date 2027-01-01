// VIWalkCamera: orbit behind the player.
#include "viwalkcamera.h"

int VIWalkCamera::SetOrbitAngleBehind()
{
    return SetOrbitAngle(before.angles[0] + 3.14159265f);
}
