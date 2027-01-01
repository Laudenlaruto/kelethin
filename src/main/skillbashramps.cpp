// SkillBash::initRamps (unit main/SkillBash), on its own: skillbash.cpp includes player.h, which conflicts with skill.h.
#include "skill.h"

// Sets the per-rank ramps, ramp by ramp.
void SkillBash::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 50;
    rampRate[0] = 9.999928f;
    rampLevel[1] = 1;
    rampBase[1] = 20;
    rampRate[1] = 1.999972f;
    rampLevel[2] = 1;
    rampBase[2] = 4;
    rampRate[2] = 0.500002f;
    rampLevel[3] = 1;
    rampBase[3] = 1;
    rampRate[3] = 0.25f;
    rampLevel[4] = 1;
    rampBase[4] = 16;
    rampRate[4] = 2.999984f;
}
