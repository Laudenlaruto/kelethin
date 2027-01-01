// Spell: what a skill casts, alone in a header that can be included anywhere. The spells themselves are in spells.h.
#ifndef SPELL_H
#define SPELL_H

#include "item.h"
#include "list.h"
#include "new.h"

class Creature;
class Skill;

extern unsigned int syncRandState;

class Spell {
public:
    signed char rank;           // 0x00: the rank of the skill that cast it
    ListHead list04;            // 0x04: ~Spell empties it
    Skill *skill;               // 0x08
    Creature *caster;           // 0x0C
    unsigned seed;              // 0x10: eRand() state
    Spell() {}                  // for the stand-ins in .cpp files that declare a spell without its constructor; goes with the last of them
    Spell(int r, Creature *c, Skill *s)
    {
        rank = r;
        caster = c;
        skill = s;
        syncRandState = syncRandState * 0x19660D + 0x3C6EF35F;
        seed = syncRandState >> 16;
    }
    unsigned eRand();
    void operator delete(void *p) { blockFree(p); }
    virtual ~Spell() {}                                 // vtable slot 0x08
    virtual void run(Point3 p, short heading);          // 0x10: Creature::runSpells calls it
    virtual void draw();                                // 0x18: Creature::draw calls it
    virtual int canQueue();                             // 0x20
};

#endif
