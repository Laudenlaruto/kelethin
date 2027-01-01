// srs/VIMotifBlender.
#include "viparticlesystem.h"

void VIMotifBlender::SetFactor(float value)
{
    if (factor != value) {
        factor = value;
        changed = 1;
    }
}
