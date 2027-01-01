// srs/VIZoneRoom.
#include "viworld.h"

int VIZoneRoom::Begin()
{
    portals[portalCount].room = destRoom;
    portals[portalCount].count = 0;
    portals[portalCount].first = vertexCount;
    portals[portalCount].flags = 0;
    return 0;
}
