// DoorSecret's constructor (unit main/Container), on its own: WorldPart's constructor is inlined in it (see
// floorswitchctor.cpp).
#include "worldpartinline.h"

// A secret door: its collision is switched on again after the part's setup, and it can be poked.
DoorSecret::DoorSecret(Point3 pos, char **tags) : WorldPart(pos, 0, tags)
{
    worldSetDoorCollision(world, door, 1);
    flags |= 0x100000;
}
