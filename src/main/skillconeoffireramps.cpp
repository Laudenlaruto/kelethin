// SkillConeOfFire::initRamps (unit main/SkillConeOfFire).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillConeOfFire::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 275;
    rampRate[0] = 5.0f;
    rampLevel[1] = 1;
    rampBase[1] = 30;
    rampRate[1] = 0.2f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.0f;
    rampLevel2[1] = 1;
    rampBase2[1] = 30;
    rampRate2[1] = 0.05f;
}
