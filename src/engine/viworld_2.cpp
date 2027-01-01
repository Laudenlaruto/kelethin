// srs/VIWorld.
#define VIWORLD_ISEMPTY
#include "viworld.h"

int VIWorld::IsEmpty()
{
    if (!tree.nodes.size && !tree.leaves.size)
        return 1;
    return 0;
}
