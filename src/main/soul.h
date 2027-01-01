// Unit main/Soul: only what the other units need to name the class (typeid).
#ifndef SOUL_H
#define SOUL_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "creature.h"

class Soul : public Creature {
public:
    ListHead owner;             // 0x3C0: the minion that carries it, linked
    ListHead prey;              // 0x3C4: whom it is thrown at
    char f3C8[0x10];            // 0x3C8: nothing uses it (createByName makes room for it)
    Soul(Point3 pos, short h, char **tags, Minion *minion);
    void setState(int newState);
    void msg_draw();
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_trigger(int id);
    int msg_save(char *buf);
    int msg_load(char *buf);
    int demonNear();
    void msg_run();
    _modelHeader *getModel();
};

#endif
