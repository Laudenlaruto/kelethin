// The lava monster's bomb (unit main/LavaMonster); LavaMonster itself is in monsters.h.
#pragma once
#include "gameobject.h"

class LavaBomb : public MissileWeapon {
public:
    short f1C4;                 // 0x1C4: the tumble (roll) of the bomb
    AnimationHeader *f1C8;      // 0x1C8: its animation
    LavaBomb(_modelHeader *model, _texture *tex, Point3 at, Point3 dir, int h, Creature *owner, AnimationHeader *anim,
             int a, int b, int c, int d, int e);
    void msg_draw();
    void msg_collision(GameObject *other);
#if defined(NONMATCHING) && !defined(LAVABOMB_RUN)     // the old draft
    void msg_run();
#endif
#if defined(LAVABOMB_RUN) || defined(FAYDARK_PC)  // lavabombrun.cpp
    void msg_run();
#endif
};
