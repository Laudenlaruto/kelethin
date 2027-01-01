// SkillShockOfFrost::initRamps (unit main/SkillShockOfFrost).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillShockOfFrost::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0x1E;
    rampRate[0] = 5.999979f;
    rampLevel[1] = 5;
    rampBase[1] = 3;
    rampRate[1] = 0.25f;
    rampLevel[2] = 5;
    rampBase[2] = 0x1B;
    rampRate[2] = 4.0f;
    rampLevel2[0] = 1;
    rampBase2[0] = 3;
    rampRate2[0] = 3.000011f;
    rampLevel2[1] = 0xA;
    rampBase2[1] = 1;
    rampRate2[1] = 0.1f;
    rampLevel2[2] = 0xA;
    rampBase2[2] = 0xE;
    rampRate2[2] = 2.0f;
}
