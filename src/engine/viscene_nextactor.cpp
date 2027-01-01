// VIScene actor iteration and environment flags.
#include "viscene.h"

ptrint VIScene::GetNextActor(ptrint index) const
{
    if (actors.Next(index) != actors.End())
        return actors.Next(index);
    return -1;
}

int VIScene::GetEnvFlags(const VIVect3 &position)
{
    int zone;
    int leaf;

    if (world.FindLeaf(position, zone, leaf) < 0)
        return -1;
    return world.zones[zone].tree.leaves[leaf].flags;
}
