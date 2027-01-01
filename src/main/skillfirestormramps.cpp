// SkillFireStorm::initRamps (unit main/SkillFireStorm).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillFireStorm::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 78;
    rampRate[0] = 5.0f;
    rampLevel[1] = 1;
    rampBase[1] = 2;
    rampRate[1] = 0.333f;
    rampLevel[2] = 1;
    rampBase[2] = 2;
    rampRate[2] = 0.333f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.0f;
    rampLevel2[1] = 1;
    rampBase2[1] = 2;
    rampRate2[1] = 0.1f;
    rampLevel2[2] = 1;
    rampBase2[2] = 2;
    rampRate2[2] = 0.1f;
}
