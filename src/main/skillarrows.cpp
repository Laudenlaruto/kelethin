// Unit main/SkillFireArrow (and the cold arrow beside it).
#include "skill.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillColdArrow::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0x28;
    rampRate[0] = 5.000841619f;
    rampLevel[1] = 1;
    rampBase[1] = 0x1F2;
    rampRate[1] = 5.604514600f;
    rampLevel[2] = 1;
    rampBase[2] = 6;
    rampRate[2] = 4.999978543f;
    rampLevel[3] = 1;
    rampBase[3] = 3;
    rampRate[3] = 0.3320029975f;
    rampLevel[4] = 1;
    rampBase[4] = 0xE;
    rampRate[4] = 2.999969960f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.0f;
}

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillFireArrow::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0x1F;
    rampRate[0] = 5.000854970f;
    rampLevel[1] = 1;
    rampBase[1] = 0x18B;
    rampRate[1] = 22.43477059f;
    rampLevel[2] = 1;
    rampBase[2] = 8;
    rampRate[2] = 0.4149989785f;
    rampLevel[4] = 1;
    rampBase[4] = 0x19;
    rampRate[4] = 2.999980928f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.0f;
}
