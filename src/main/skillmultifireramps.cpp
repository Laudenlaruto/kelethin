// SkillMultiFire::initRamps (unit main/SkillMultiFire).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillMultiFire::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 120;
    rampRate[0] = 10.000848f;
    rampLevel[1] = 1;
    rampBase[1] = 478;
    rampRate[1] = 7.294914f;
    rampLevel[2] = 1;
    rampBase[2] = 2;
    rampRate[2] = 0.201002f;
    rampLevel[4] = 1;
    rampBase[4] = 5;
    rampRate[4] = 1.999977f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.0f;
    rampLevel2[1] = 1;
    rampBase2[1] = 450;
    rampRate2[1] = 4.0f;
    rampLevel2[2] = 1;
    rampBase2[2] = 2;
    rampRate2[2] = 0.1f;
}
