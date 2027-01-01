// SkillMinorHealing (main/SkillMinorHealing).
#include "spells.h"
#include "skill.h"
#include "vec.h"


void SkillMinorHealing::initRamps()
{
    rampBase[0] = 15;
    rampRate[0] = 2.999935f;
    rampLevel[0] = 1;
    rampLevel[4] = 1;
    rampBase[4] = 0xAD;
    rampRate[4] = 7.999808f;
}

void SkillMinorHealing::getRankDescription(unsigned short *buf, int level)
{
    float v = evaluateRampAtRank(0, level);
    usprintf(buf, textGetString("minorhealing_rankdesc"), v, 0, 0, 0, 0, 0, 0, 0);
}

float SkillMinorHealing::getEnergyCost(int level)
{
    return energyCostRamp4(level, 20);
}

int SkillMinorHealing::getLevelRequirement(int level)
{
    return 20;
}

void *blockAlloc(int size);

Spell *SkillMinorHealing::cast(int rank, Creature *c, Point3 at, short heading)
{
    int r = tweekRank(rank, 20);
    SpellMinorHealing *s = new (blockAlloc(sizeof(SpellMinorHealing))) SpellMinorHealing(r, c, this);
    return s;
}
