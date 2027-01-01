// SkillHolyStrike::initRamps (unit main/SkillHolyStrike).
#include "skill.h"

void SkillHolyStrike::initRamps()
{
    float a = 4.000006f;
    float b = 9.999926f;
    rampBase[0] = 0x12;
    rampRate[0] = a;
    rampBase[1] = 0x23;
    a = 1;
    rampRate[1] = b;
    rampLevel[2] = 5;
    rampLevel[0] = a;
    rampLevel[1] = 1;
    rampBase[2] = 1;
    rampRate[2] = 0.25f;
}
