// srs/VIZoneTree.
#include "viworld.h"

class VIZoneNode;
class VIZoneLeaf;

int VIZoneTree::Clear()
{
    if (nodes.Clear() < 0)
        return -1;
    return leaves.Clear() < 0 ? -1 : 0;
}
