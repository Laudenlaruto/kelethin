// MummySnake's constructor (main/MummyKing), on its own.
#define MUMMYSNAKE_RUN          // and its destructor
#include "gameobject.h"
#include "creature.h"
#include "monsters.h"
#include "list.h"

void objectAddToRunList(GameObject *o);

// Sent by `from`; it follows `to`, or the nearest player when there is none. It lives six seconds.
MummySnake::MummySnake(Point3 pos, short heading, GameObject *from, GameObject *to, AnimationHeader *hitSound) : GameObject(pos, 0, 0)
{
    anim = hitSound;
    flags |= 9;
    listOnewayLink(&master, LINKS(from), from);
    if (to)
        listOnewayLink(&prey, LINKS(to), to);
    endFrame = frameNm + 360;
    objectAddToRunList(this);
}
