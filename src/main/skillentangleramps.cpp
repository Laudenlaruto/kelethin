// SkillEntangle::initRamps (unit main/SkillEntangle).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillEntangle::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 1;
    rampRate[0] = 0.333f;
    rampLevel[1] = 1;
    rampBase[1] = 5;
    rampRate[1] = 0.333f;
    rampLevel[2] = 1;
    rampBase[2] = 0x32;
    rampRate[2] = 1.999971f;
    rampLevel[4] = 1;
    rampBase[4] = 0x1E;
    rampRate[4] = 3.00099f;
}
