// VIRadialFloraSystem: the constructor, and CalcZoneIndex.
#include "viscene.h"

VIRadialFloraSystem::VIRadialFloraSystem()
{
    scene = 0;
    current.zone = -1;
    raster = 0;
    collide = 0;
    for (int i = 0; i < 9; i++)
        swatches[i] = 0;
}

int VIRadialFloraSystem::CalcZoneIndex(VIRadialFloraLoc &location)
{
    int leaf;
    VIVect3 center;
    scene->GetWorldGridCenter(location.grid.x, location.grid.y, center);
    scene->world.FindLeaf(center, location.zone, leaf);
    return 0;
}
