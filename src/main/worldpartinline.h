// WorldPart's constructor as an inline definition, for the derived constructors that have it inlined (the out-of-line
// copy lives in container.cpp, which must not include this).
#ifndef WORLDPARTINLINE_H
#define WORLDPARTINLINE_H

#include "gameobject.h"
#include "map.h"

extern char D_00485358[];   // "name"
int worldFindClosestDoor(_worldHeader *w, Point3 pos);
void worldSetDoorCollision(_worldHeader *w, int door, int on);
int worldGetDoorHeight(_worldHeader *w, int door);
void objectAddToDeleteList(GameObject *o);

inline WorldPart::WorldPart(Point3 pos, resourceMap *res, char **tags) : GameObject(pos, res, tags)
{
    flags |= 0x100003;
    if (findTagString(D_00485358, 0))
        flags &= ~0x100000;
    door = worldFindClosestDoor(world, this->pos);
    worldSetDoorCollision(world, door, 1);
    doorHeight = worldGetDoorHeight(world, door);
    if (door < 0)
        objectAddToDeleteList(this);
}

#endif
