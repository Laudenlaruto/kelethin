// srs/VIAtmosphere: how far the sky has clouded over.

#include "viatmosphere.h"

float VIAtmosphere::GetOvercastInterp()
{
    if (stormy == 0) {
        if (nextStormy == 0)
            return 0.0f;
        if (nextStormy == 1)
            return blend;
    }
    if (stormy == 1 && nextStormy == 0)
        return 1.0f - blend;
    return 1.0f;
}
