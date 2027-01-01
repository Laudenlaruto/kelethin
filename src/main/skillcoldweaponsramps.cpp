// SkillColdWeapons::initRamps (unit main/SkillColdWeapons).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillColdWeapons::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0xE;
    rampRate[0] = 2.0f;
    rampLevel[1] = 1;
    rampBase[1] = 0xF;
    rampRate[1] = 2.0f;
    rampLevel[2] = 6;
    rampBase[2] = 0xC;
    rampRate[2] = 1.0f;
    rampLevel[3] = 6;
    rampBase[3] = 0x19;
    rampRate[3] = 0.999989f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.000015f;
}
