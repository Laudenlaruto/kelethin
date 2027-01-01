// Creature::turnToFace (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

// Turns towards `target` (away from it with what == 1), faster and faster but never more than its turning speed lets it; returns how far it still was.
int Creature::turnToFace(int what, Point3 target)
{
    int most = (int)(turnSpeed * 1092.2667f);
    int dir = iatan2(target.y - pos.y, target.x - pos.x);
    if (what == 1)
        dir += 0x8000;
    short turn = dir - heading;
    turnVel += (int)(turn * 0.05f);
    turnVel -= (int)(sqrtf(0.2f) * turnVel);
    if (turnVel > most)
        turnVel = most;
    else if (turnVel < -most)
        turnVel = -most;
    if (slowPct > 0 && slowPct <= 60)
        heading += (int)(turnVel * ((60 - slowPct) * 0.016666666f));
    else
        heading += turnVel;
    return turn;
}
