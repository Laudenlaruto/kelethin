// SkillHealing (main/SkillHealing).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillHealing::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 15;
    rampRate[0] = 5.000057f;
    rampLevel[1] = 5;
    rampBase[1] = 5;
    rampRate[1] = 0.499957f;
    rampLevel[2] = 5;
    rampBase[2] = 15;
    rampRate[2] = 4.999977f;
    rampLevel[4] = 1;
    rampBase[4] = 88;
    rampRate[4] = 9.999557f;
}
