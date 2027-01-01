// SkillRoot::initRamps (unit main/SkillRoot).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillRoot::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 1;
    rampRate[0] = 0.332983f;
    rampLevel[1] = 1;
    rampBase[1] = 5;
    rampRate[1] = 0.333f;
    rampLevel[2] = 1;
    rampBase[2] = 50;
    rampRate[2] = 2.000991f;
    rampLevel[4] = 1;
    rampBase[4] = 88;
    rampRate[4] = 4.000011f;
}
