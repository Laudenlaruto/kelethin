// SkillRepulseUndead (main/SkillRepulseUndead).
#include "skill.h"

void SkillRepulseUndead::initRamps()
{
    rampBase[0] = 200;
    rampRate[0] = 10.0f;
    rampLevel[1] = (rampLevel[0] = 1);
    rampBase[1] = 6;
    rampRate[1] = 0.5f;
}
