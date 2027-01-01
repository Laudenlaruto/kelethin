// Unit main/SkillUndeadShield (the skill's per-rank ramps; its spells are in skillundeadshield.cpp).
#include "skill.h"


// Sets the per-rank ramps, ramp by ramp.
void SkillUndeadShield::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 5;
    rampRate[0] = 5.0f;
    rampLevel[1] = 1;
    rampBase[1] = 0xA;
    rampRate[1] = 1.249995f;
    rampLevel[2] = 1;
    rampBase[2] = 3;
    rampRate[2] = 3.0f;
}
