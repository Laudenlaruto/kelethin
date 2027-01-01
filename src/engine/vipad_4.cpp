// srs/VIPad.
#include "vipad.h"

void VIPad::VibrateHf(int duration)
{
    if (IsReady()) {
        power[0] = 1;
        stopTimeHf = time + duration;
        vibrating = 1;
    }
}
