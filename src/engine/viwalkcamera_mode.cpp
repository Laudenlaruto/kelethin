// VIWalkCamera::SetCameraMode.
#include "viwalkcamera.h"

int VIWalkCamera::SetCameraMode(VIWalkCameraMode newMode)
{
    mode = newMode;
    if (newMode == VIWALKCAMERA_3) {
        now.state |= 0x100;
        before.state |= 0x100;
        now.targetHeading = now.angles[0];
        before.targetHeading = before.angles[0];
    } else {
        now.state &= ~0x100;
        before.state &= ~0x100;
    }
    return 0;
}
