// SkillHammerOfWrath::initRamps (unit main/SkillHammerOfWrath).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillHammerOfWrath::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 40;
    rampRate[0] = 2.0f;
    rampLevel[1] = 1;
    rampBase[1] = 15;
    rampRate[1] = 2.0f;
    rampLevel[2] = 1;
    rampBase[2] = 5;
    rampRate[2] = 2.5f;
}
