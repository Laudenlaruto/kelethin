// SkillLightningWeapons::initRamps (unit main/SkillLightningWeapons).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillLightningWeapons::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 6;
    rampRate[0] = 2.0f;
    rampLevel[1] = 1;
    rampBase[1] = 0xF;
    rampRate[1] = 2.0f;
    rampLevel[2] = 6;
    rampBase[2] = 8;
    rampRate[2] = 1.0f;
    rampLevel[3] = 6;
    rampBase[3] = 0x15;
    rampRate[3] = 0.999997f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 1.999997f;
}
