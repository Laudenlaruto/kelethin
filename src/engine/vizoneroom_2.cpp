// srs/VIZoneRoom.
#include "viworld.h"

int VIZoneRoom::CalcDataSize()
{
    portals = 0;
    vertices = (VIVect3 *)(portalMax * sizeof(VIZonePortal));
    dataSize = portalMax * sizeof(VIZonePortal) + vertexMax * sizeof(VIVect3);
    return 0;
}
