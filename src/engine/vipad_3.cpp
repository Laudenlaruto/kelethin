// srs/VIPad.
#include "vipad.h"

void VIPad::VibrateLf(unsigned char power, int duration)
{
    if (IsReady()) {
        this->power[1] = power;
        vibrating = 1;
        stopTimeLf = time + duration;
    }
}
