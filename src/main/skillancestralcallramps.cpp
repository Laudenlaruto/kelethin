// SkillAncestralCall::initRamps (unit main/SkillAncestralCall).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillAncestralCall::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0x7D;
    rampRate[0] = 4.999983f;
    rampLevel[1] = 1;
    rampBase[1] = 0x6E;
    rampRate[1] = 2.001964f;
    rampLevel[2] = 1;
    rampBase[2] = 0x14;
    rampRate[2] = 1.001994f;
    rampLevel[3] = 1;
    rampBase[3] = 4;
    rampRate[3] = 0.507001f;
    rampLevel[4] = 1;
    rampBase[4] = 0x55;
    rampRate[4] = 4.000934f;
}
