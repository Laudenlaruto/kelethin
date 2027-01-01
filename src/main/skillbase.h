// Skill: the base of the player's skills, alone in a header that can be included anywhere. The skills themselves are in skill.h.
#ifndef SKILLBASE_H
#define SKILLBASE_H

class Creature;
class GameObject;
class Spell;
struct ListHead;
struct Point3;

// The vptr sits at 0x60 (GCC 2 puts it behind the members of the class with the first virtual function). The functions are inline in
// the game; their bodies are in skillunit.h, which only skill.cpp has (the unit their copies in the game belong to).
class Skill {
public:
    const char *name;           // 0x00: internal skill name
    int flags;                  // 0x04: bit 0 = may be used by a creature that is not under the player's control
    int kind;                   // 0x08: SkillSlot::kind takes it: 3 for the skills that start at rank 1; 1 = the spell it makes is linked to the caster
    short maxRank;              // 0x0C: 30 for most skills. Player::castDelay takes it as the frames before the next cast (SkillHarmTouch: 300), so the name is doubtful
    // Two sets of five ramps, for players and for creatures, each a level, a base value and what every rank adds, stored as columns.
    short rampLevel[5];         // 0x0E
    short rampBase[5];          // 0x18
    float rampRate[5];          // 0x24
    short rampLevel2[5];        // 0x38
    short rampBase2[5];         // 0x42
    float rampRate2[5];         // 0x4C
    Skill() {}
    Skill(int rank) { maxRank = rank; }
    Skill(int rank, int v)
    {
        kind = v;
        maxRank = rank;
    }
    Skill(int rank, char owned)
    {
        maxRank = rank;
        flags = owned;
    }
    virtual int canCast(Creature *c);                                               // vtable slot 0x08
    virtual Spell *cast(int rank, Creature *c, Point3 at, short heading);              // 0x10
    virtual Spell *piggyBackCast(int rank, Creature *c, Point3 at, short heading);     // 0x18
    virtual void getRankDescription(unsigned short *buf, int level);                // 0x20
    virtual int getSkillPointCost(int level) { return level; }                      // 0x28
    virtual int getLevelRequirement(int level);                                     // 0x30
    virtual float getEnergyCost(int level);                                         // 0x38
    virtual void *getIcon();                                                        // 0x40
    // Damage range of a ramp: its value plus and minus the share spread of it (a random part of that if random).
    virtual void getRampDamage(int index, int rank, float spread, int random, int *lo, int *hi);    // 0x48
    virtual void initRamps();                                                       // 0x50
    virtual int evaluateRampAtRank(int index, int rank);                            // 0x58: the value of a ramp for a player
    virtual int evaluateCreatureRampAtRank(int index, int rank);                    // 0x60: the same for a creature
    // The player's value if who (or the object at the head of the list) is a player's, otherwise the creature's.
    virtual int evaluateRampAtRank(int index, int rank, GameObject *who);           // 0x68
    virtual int evaluateRampAtRank(int index, int rank, ListHead *who);             // 0x70
    virtual int tweekRank(int level, int flag);                                     // 0x78
    virtual float energyCostRamp4(int level, int rank);                             // 0x80
};

#endif
