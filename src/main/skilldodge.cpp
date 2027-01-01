// SkillDodge (main/SkillDodge).
#include "skill.h"



SkillDodge::SkillDodge() : Skill(30, 3)
{
    name = "dodge";
    flags = 0;
}

void SkillDodge::initRamps()
{
    rampRate[0] = 2.999984f;
    rampLevel[0] = 1;
    rampLevel2[0] = 1;
    rampBase[0] = 5;
    rampBase2[0] = 5;
    rampRate2[0] = 1.0f;
}

void SkillDodge::getRankDescription(unsigned short *buf, int level)
{
    int v = evaluateRampAtRank(0, level);
    usprintf(buf, textGetString("dodge_rankdesc"), (float)v, 0, 0, 0, 0, 0, 0, 0);
}

float SkillDodge::getEnergyCost(int level)
{
    tweekRank(level, 1);
    return 0.0f;
}

float SkillDodge::getDeflectionChance(int level)
{
    if (!level)
        return 0.0f;
    int rank = tweekRank(level, 1);
    return evaluateRampAtRank(0, rank) * 0.01f;
}
