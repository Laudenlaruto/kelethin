// SkillBlessed (main/SkillBlessed).
#include "spells.h"
#include "skill.h"


// Sets the per-rank ramps, ramp by ramp.
void SkillBlessed::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 90;
    rampRate[0] = 10.0f;
    rampLevel[1] = 1;
    rampBase[1] = 30;
    rampRate[1] = 0;
    rampLevel[2] = 1;
    rampBase[2] = 1;
    rampRate[2] = 0.3334f;
    rampLevel[4] = 1;
    rampBase[4] = 1;
    rampRate[4] = 1.0f;
}

int SpellBlessed::getRegenAmount()
{
    return skill->evaluateRampAtRank(0, rank);
}
