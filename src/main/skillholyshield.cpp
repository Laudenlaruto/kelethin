// SkillHolyShield (main/SkillHolyShield).
#include "skill.h"


void SkillHolyShield::initRamps()
{
    rampLevel[1] = (rampLevel[0] = 1);
    rampBase[0] = 5;
    rampRate[0] = 2.999979f;
    rampBase[1] = 10;
    rampRate[1] = 0.250002f;
    rampLevel[4] = 1;
    rampBase[4] = 24;
    rampRate[4] = 2.99999f;
}
