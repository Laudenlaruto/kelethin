// The member functions of Skill and of the three plain skills, which are inline in the game. No file is the home of such a class, so the first one that
// needs its vtable has all of them, out of line, behind its own code (0x3131B8 to 0x313D1F).
// skill.h includes this for skill.cpp only.
#include "item.h"

#ifdef FAYDARK_PC              // GameObject and __listNode with 8-byte pointers
struct RampObject { char pad[0x20]; unsigned int flags; };
struct RampNode { char pad[0x18]; RampObject *object; };
#else
struct RampObject { char pad[0xC]; unsigned int flags; };
struct RampNode { char pad[0xC]; RampObject *object; };
#endif
void ustrcpy(unsigned short *dst, unsigned short *src);
void *lumpFindResource(char *lump, char *tex);

// The synchronised generator as a fraction in [0, 1).
static inline float syncFrand()
{
    return syncRand() * (1.0f / 65536.0f);
}

// Rounds half away from zero. The argument is evaluated twice.
#define ROUND(x) ((x) >= 0.0f ? (x) + 0.5f : (x) - 0.5f)

inline int Skill::canCast(Creature *c) { return 1; }

inline Spell *Skill::cast(int rank, Creature *c, Point3 at, short heading) { return 0; }

inline Spell *Skill::piggyBackCast(int rank, Creature *c, Point3 at, short heading) { return 0; }

inline void Skill::getRankDescription(unsigned short *buf, int level) { ustrcpy(buf, textGetString("no")); }

inline int Skill::getLevelRequirement(int level) { return 0; }

inline float Skill::getEnergyCost(int level) { return 1.0f; }

inline void *Skill::getIcon() { return lumpFindResource("icons.lmp", "icblank.tex"); }

// Damage range of a ramp: its value plus and minus the share spread of it (a random part of that if random).
inline void Skill::getRampDamage(int index, int rank, float spread, int random, int *lo, int *hi)
{
    int value = evaluateRampAtRank(index, rank);
    if (random) {
        *lo = (int)ROUND(value - value * syncFrand() * spread);
    } else {
        *lo = (int)ROUND(value - value * spread);
    }
    if (*lo <= 0) {
        *lo = 1;
    }
    if (random) {
        *hi = (int)ROUND(value + value * syncFrand() * spread);
    } else {
        *hi = (int)ROUND(value + value * spread);
    }
    if (*hi <= 0) {
        *hi = 1;
    }
}

// Gives every ramp the default: from rank 0, one plus twice the rank.
inline void Skill::initRamps()
{
    for (int i = 0; i < 5; i++) {
        rampLevel[i] = 0;
        rampBase[i] = 1;
        rampRate[i] = 2.0f;
    }
}

// The rounded value of a ramp at a rank: nothing below its threshold.
inline int Skill::evaluateRampAtRank(int index, int rank)
{
    if (rank == 0)
        return 0;
    if (rank < rampLevel[index])
        return 0;
    return (int)ROUND((float)rampBase[index] + rampRate[index] * (float)(rank - rampLevel[index]));
}

inline int Skill::evaluateCreatureRampAtRank(int index, int rank)
{
    if (rank == 0)
        return 0;
    if (rank < rampLevel2[index])
        return 0;
    return (int)ROUND((float)rampBase2[index] + rampRate2[index] * (float)(rank - rampLevel2[index]));
}

// The value of a ramp for a player-flagged object, otherwise the creature's.
inline int Skill::evaluateRampAtRank(int index, int rank, GameObject *who)
{
    if (who && (((RampObject *)who)->flags & 0x40))
        return evaluateRampAtRank(index, rank);
    return evaluateCreatureRampAtRank(index, rank);
}

// The same, judged by the first object of a list.
inline int Skill::evaluateRampAtRank(int index, int rank, ListHead *who)
{
    RampNode *n = *(RampNode **)who;
    if (n && (n->object->flags & 0x40))
        return evaluateRampAtRank(index, rank);
    return evaluateCreatureRampAtRank(index, rank);
}

inline int Skill::tweekRank(int level, int flag) { return level; }

// The fourth value of the skill at its current rank, as a float.
inline float Skill::energyCostRamp4(int level, int rank) { return (float)evaluateRampAtRank(4, tweekRank(level, rank)); }

inline SkillBlunt::SkillBlunt() : Skill(30, 3) { name = "Blunt"; flags = 0; }

inline void SkillBlunt::getRankDescription(unsigned short *buf, int level)
{
    int v = 0;
    if (level > 0)
        v = level * 5 + 10;
    usprintf(buf, textGetString("BluntDesc"), (float)v, 0, 0, 0, 0, 0, 0, 0);
}

inline int SkillBlunt::getLevelRequirement(int level) { return level * 4; }

inline SkillSlashing::SkillSlashing() : Skill(30, 3) { name = "Slashing"; flags = 0; }

inline void SkillSlashing::getRankDescription(unsigned short *buf, int level)
{
    int v = 0;
    if (level > 0)
        v = level * 5 + 10;
    usprintf(buf, textGetString("SlashingDesc"), (float)v, 0, 0, 0, 0, 0, 0, 0);
}

inline int SkillSlashing::getLevelRequirement(int level) { return level * 4; }

inline SkillResistPoison::SkillResistPoison() : Skill(30, 3) { name = "resistpoison"; flags = 0; }

inline void SkillResistPoison::getRankDescription(unsigned short *buf, int level)
{
    usprintf(buf, textGetString("damagePerSecond"), (float)(level * 5), 0, 0, 0, 0, 0, 0, 0);
}

inline int SkillResistPoison::getLevelRequirement(int level) { return level * 4; }
