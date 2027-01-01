// srs/VIZoneRoom.
#include "viworld.h"

int VIZoneRoom::End()
{
    CalcPortalPlane(portalCount);
    portalCount++;
    return 0;
}
