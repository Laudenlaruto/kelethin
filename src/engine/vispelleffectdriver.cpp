// srs/VISpellEffectDriver.
#include "vispelleffect.h"

int VISpellEffectDriver::AddSecondaryTarget(ptrint target)
{
    if (numTargets == 8)
        return -1;
    targets[numTargets++] = target;
    return 0;
}
