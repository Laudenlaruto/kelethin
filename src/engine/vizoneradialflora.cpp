// srs/VIZoneRadialFlora.
#include "viradialflora.h"

int VIZoneRadialFlora::Init()
{
    return Clear() < 0 ? -1 : 0;
}
