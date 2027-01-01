// srs/VIAtmosphere.

#include "viatmosphere.h"

void VIAtmosphere::SetIntensity(float value)
{
    if (value > 0.0f && intensity == 0.0f)
        ClearAllSplashes();
    intensity = value;
}
