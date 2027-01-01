// Array set-up and tear-down of srs/VIWorld and its trees. The classes are partial: only the
// members these functions touch.
#include "viworld.h"

struct VIWorldNode;
struct VIWorldLeaf;
struct VIZoneNode;
struct VIZoneLeaf;
class VIZone;
struct VIWorldRegion;

int VIWorldTree::Init(int numNodes, int numLeaves)
{
    if (nodes.Init(numNodes) < 0)
        return -1;
    return leaves.Init(numLeaves) < 0 ? -1 : 0;
}

int VIZoneTree::Init(int numNodes, int numLeaves)
{
    if (nodes.Init(numNodes) < 0)
        return -1;
    return leaves.Init(numLeaves) < 0 ? -1 : 0;
}

int VIWorld::Clear()
{
    if (zones.Clear() < 0 || tree.Clear() < 0)
        return -1;
    return regions.Clear() < 0 ? -1 : 0;
}
