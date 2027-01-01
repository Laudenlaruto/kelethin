// SkillShieldBash::initRamps (unit main/SkillShieldBash).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillShieldBash::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0x1E;
    rampRate[0] = 4.999985f;
    rampLevel[1] = 1;
    rampBase[1] = 0x14;
    rampRate[1] = 2.000005f;
    rampLevel[2] = 1;
    rampBase[2] = 4;
    rampRate[2] = 0.499999f;
    rampLevel[3] = 1;
    rampBase[3] = 1;
    rampRate[3] = 0.250001f;
    rampLevel[4] = 1;
    rampBase[4] = 0x1B;
    rampRate[4] = 4.001974f;
}
