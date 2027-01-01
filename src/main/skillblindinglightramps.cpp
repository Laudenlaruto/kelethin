// SkillBlindingLight::initRamps (unit main/SkillBlindingLight).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillBlindingLight::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 50;
    rampRate[0] = 2.0f;
    rampLevel[1] = 1;
    rampBase[1] = 35;
    rampRate[1] = 3.0f;
    rampLevel[2] = 1;
    rampBase[2] = 3;
    rampRate[2] = 0.333333f;
    rampLevel[3] = 1;
    rampBase[3] = 2;
    rampRate[3] = 0.25f;
}
