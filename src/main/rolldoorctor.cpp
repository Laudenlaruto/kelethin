// RollDoor's constructor (unit main/Container), on its own: WorldPart's constructor is inlined in it (see
// floorswitchctor.cpp).
#include "worldpartinline.h"

extern GameObject::resourceMap rollDoorResourceMap[];

RollDoor::RollDoor(Point3 pos, short heading, char **tags) : WorldPart(pos, rollDoorResourceMap, tags)
{
    c28 = 72;
    c29 = 84;
    this->heading = heading;
    flags &= ~2;
    worldSetDoorCollision(world, door, 1);
}
