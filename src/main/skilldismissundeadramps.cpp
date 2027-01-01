// SkillDismissUndead::initRamps (unit main/SkillDismissUndead).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillDismissUndead::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 250;
    rampRate[0] = 7.0f;
    rampLevel[1] = 1;
    rampBase[1] = 50;
    rampRate[1] = 7.0f;
    rampLevel[2] = 1;
    rampBase[2] = 3;
    rampRate[2] = 0.25f;
}
