// Unit main/SkillDiseaseTrail.
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp: the level it starts at, its base value and what each rank adds.
void SkillDiseaseTrail::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 10;
    rampRate[0] = 2.0f;
    rampLevel[1] = 1;
    rampBase[1] = 3;
    rampRate[1] = 0.333f;
}
