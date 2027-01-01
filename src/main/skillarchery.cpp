// SkillArchery (main/SkillArchery).
#include "skill.h"



SkillArchery::SkillArchery() : Skill(30, 3)
{
    name = "archery";
    flags = 0;
}

void SkillArchery::initRamps()
{
    rampRate[0] = 4.99995f;
    rampBase[0] = 15;
    rampLevel[0] = 1;
    rampLevel[4] = 1;
    rampBase[4] = 1;
    rampRate[4] = 1.0f;
}

void SkillArchery::getRankDescription(unsigned short *buf, int level)
{
    float v = evaluateRampAtRank(0, level);
    usprintf(buf, textGetString("archery_rankdesc"), v, 0, 0, 0, 0, 0, 0, 0);
}

float SkillArchery::getEnergyCost(int level)
{
    return energyCostRamp4(level, 20);
}

float SkillArchery::getDamageScale(int level)
{
    int rank = tweekRank(level, 20);
    return evaluateRampAtRank(0, rank) * 0.01f;
}
