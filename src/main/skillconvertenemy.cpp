// SkillConvertEnemy (main/SkillConvertEnemy).
#include "skill.h"


// Sets the per-rank ramps, ramp by ramp.
void SkillConvertEnemy::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 1;
    rampRate[0] = 0.2f;
    rampLevel[1] = 1;
    rampBase[1] = 15;
    rampRate[1] = 1.0f;
    rampLevel[2] = 1;
    rampBase[2] = 40;
    rampRate[2] = 1.999987f;
    rampLevel[4] = 1;
    rampBase[4] = 97;
    rampRate[4] = 6.999815f;
}
