// Unit main/Ulthork: only the parts the decompiled functions use so far.
#ifndef ULTHORK_H
#define ULTHORK_H

#include "creature.h"

class Ulthork : public Creature {
public:
    int f3C0;                   // 0x3C0: saved with the creature, cleared when its state is 10
    fxWeaponState fxState;      // 0x3C4: the weapon effect
    item::description attack;   // 0x408: the effects of its attacks
    char phase;                 // 0x450: 2 = its glowing form (glowType 6, chunk set 1)
    char pad451[0x458 - 0x451];
    Ulthork(Point3 pos, short heading, char **tags);
    void setState(int newState);
    void msg_draw();
    void msg_run();
    void setCastGlow()          // the colours of the glow of its spells
    {
        attack.pad10[0] = 0;
        attack.pad10[1] = 0x80;
        attack.pad10[2] = 0xFF;
        attack.pad10[3] = 0x32;
        attack.pad18[0] = 0;
        attack.pad18[1] = 0x80;
        attack.pad18[2] = 0xFF;
        attack.pad18[3] = 0x96;
    }
    int msg_save(char *buf);
    int msg_load(char *buf);
};

#endif
