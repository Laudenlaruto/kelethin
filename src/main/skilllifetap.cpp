// SkillLifeTap (main/SkillLifeTap).
#include "skill.h"
#include "vec.h"


void SkillLifeTap::initRamps()
{
    rampBase[0] = 10;
    rampRate[0] = 0.748994f;
    rampLevel[1] = (rampLevel[0] = 1);
    rampBase[1] = 15;
    rampRate[1] = 4.999902f;
}

Spell *SkillLifeTap::cast(int rank, Creature *c, Point3 at, short heading)
{
    return 0;
}
