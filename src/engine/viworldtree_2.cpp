// srs/VIWorldTree.
#include "viworld.h"

class VIWorldNode;
class VIWorldLeaf;

int VIWorldTree::Clear()
{
    if (nodes.Clear() < 0)
        return -1;
    return leaves.Clear() < 0 ? -1 : 0;
}
