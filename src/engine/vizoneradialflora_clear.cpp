// srs/VIZoneRadialFlora: clearing the three tables.
#include "viradialflora.h"

class VIRadialFloraModel;
class VIRadialFloraDist;
class VIRadialFloraSet;

int VIZoneRadialFlora::Clear()
{
    if (models.Clear() < 0 || dists.Clear() < 0)
        return -1;
    if (sets.Clear() < 0)
        return -1;
    return 0;
}
