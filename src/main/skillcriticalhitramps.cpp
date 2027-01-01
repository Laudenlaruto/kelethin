// SkillCriticalHit::initRamps (unit main/SkillCriticalHit).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillCriticalHit::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 10;
    rampRate[0] = 2.999985f;
    rampLevel[1] = 1;
    rampBase[1] = 6;
    rampRate[1] = 1.000993f;
    rampLevel[2] = 1;
    rampBase[2] = 20;
    rampRate[2] = 0.999986f;
    rampLevel[4] = 1;
    rampBase[4] = 36;
    rampRate[4] = 3.999994f;
}
