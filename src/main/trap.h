// Trap (unit main/Container): a box in the world that starts a script when a player walks into it.
#ifndef TRAP_H
#define TRAP_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobjectbase.h"

class Trap : public GameObject {
public:
    char wasInside[4];          // 0x4C: per player: he was in the box a frame ago
    Trap(Point3 pos, short heading, char **tags);
    void msg_run();             // first: the key function (container.cpp)
    void msg_draw();
};

#endif
