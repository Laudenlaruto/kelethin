// VIAtmosphere::SetLavastormIntensity.
#include "viatmosphere.h"

void VIAtmosphere::SetLavastormIntensity(float intensity)
{
    if (fireDefinition != -1 && smokeDefinition != -1) {
        if (intensity > 0.0f && lavastormIntensity == 0.0f)
            ClearAllFireballs();
        lavastormIntensity = intensity;
    }
}
