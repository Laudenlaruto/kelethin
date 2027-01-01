// SkillRiposte (main/SkillRiposte).
#include "skill.h"
#include "vec.h"


// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillRiposte::initRamps()
{
    rampLevel[0] = 0;
    rampBase[0] = 20;
    rampRate[0] = 4.0f;
    rampLevel[1] = 1;
    rampBase[1] = 10;
    rampRate[1] = 0.0f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.000009f;
    rampLevel2[1] = 1;
    rampBase2[1] = 15;
    rampRate2[1] = 0.0f;
}

Spell *SkillRiposte::cast(int rank, Creature *c, Point3 at, short heading)
{
    return 0;
}
