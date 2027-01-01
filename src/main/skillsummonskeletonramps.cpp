// SkillSummonSkeleton::initRamps (unit main/SkillSummonSkeleton).
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillSummonSkeleton::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 13;
    rampRate[0] = 1.0f;
    rampLevel[1] = 1;
    rampBase[1] = 5;
    rampRate[1] = 5.0f;
}
