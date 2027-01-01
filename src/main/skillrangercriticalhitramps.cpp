// SkillRangerCriticalHit::initRamps (unit main/SkillRangerCriticalHit).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillRangerCriticalHit::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0xA;
    rampRate[0] = 2.999991f;
    rampLevel[1] = 5;
    rampBase[1] = 2;
    rampRate[1] = 0.5f;
    rampLevel[2] = 1;
    rampBase[2] = 0xF;
    rampRate[2] = 1.0f;
    rampLevel[4] = 1;
    rampBase[4] = 0x24;
    rampRate[4] = 0;
}
