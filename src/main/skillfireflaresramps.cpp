// SkillFireFlares::initRamps (unit main/SkillFireFlares).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillFireFlares::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 86;
    rampRate[0] = 3.99999f;
    rampLevel[1] = 7;
    rampBase[1] = 32;
    rampRate[1] = 0.999999f;
    rampLevel[2] = 1;
    rampBase[2] = 8;
    rampRate[2] = 0.999994f;
    rampLevel[3] = 1;
    rampBase[3] = 1;
    rampRate[3] = 0.333f;
}
