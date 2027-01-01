// Unit main/Demon.
#ifndef DEMON_H
#define DEMON_H

#include "creature.h"

extern GameObject::resourceMap demonResourceMap[];

class Demon : public Creature {
public:
    int attackVariant;          // 0x3C0: which of the demon's attachment models is drawn with it (0 for none)
    int f3C4;                   // 0x3C4
    char pad3C8[0x408 - 0x3C8];
    item::description attack;   // 0x408: the effects of its attacks (set by initAttackVariant)
    Demon(Point3 pos, short heading, char **tags);
    void initAttackVariant();
    void dropWeapon();
    void msg_draw();
    int msg_load(char *buf);
    int msg_save(char *buf);
    int isEnemy(GameObject *other);
    void setState(int newState);
#if defined(DEMON_RUN) || defined(FAYDARK_PC)  // demonrun.cpp
    void msg_run();
#endif
};

#endif
