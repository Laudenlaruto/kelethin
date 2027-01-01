// SkillPoisonArrow::initRamps (unit main/SkillPoisonArrow).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillPoisonArrow::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 40;
    rampRate[0] = 2.999963f;
    rampLevel[1] = 1;
    rampBase[1] = 366;
    rampRate[1] = 30.738686f;
    rampLevel[2] = 1;
    rampBase[2] = 1;
    rampRate[2] = 0.5999f;
    rampLevel[3] = 1;
    rampBase[3] = 3;
    rampRate[3] = 0.251002f;
    rampLevel[4] = 1;
    rampBase[4] = 37;
    rampRate[4] = 2.999977f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 1.999987f;
}
