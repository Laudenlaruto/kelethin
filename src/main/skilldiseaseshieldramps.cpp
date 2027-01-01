// SkillDiseaseShield::initRamps (unit main/SkillDiseaseShield).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillDiseaseShield::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 20;
    rampRate[0] = 2.0f;
    rampLevel[1] = 1;
    rampBase[1] = 2;
    rampRate[1] = 0.250008f;
    rampLevel[2] = 1;
    rampBase[2] = 5;
    rampRate[2] = 0.249999f;
    rampLevel2[0] = 1;
    rampBase2[0] = 1;
    rampRate2[0] = 2.0f;
    rampLevel2[1] = 1;
    rampBase2[1] = 5;
    rampRate2[1] = 0.05f;
    rampLevel2[2] = 1;
    rampBase2[2] = 1;
    rampRate2[2] = 0.1f;
}
