// VIRadialFloraSystem: in which zone a place of its grid lies.
#include "viscene.h"

int VIRadialFloraSystem::CalcZoneIndex(VIRadialFloraLoc &at)
{
    int leaf;
    VIVect3 center;
    scene->GetWorldGridCenter(at.grid.y, at.grid.x, center);
    scene->world.FindLeaf(center, at.zone, leaf);
    return 0;
}
