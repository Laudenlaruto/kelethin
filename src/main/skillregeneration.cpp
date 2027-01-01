// SkillRegeneration (main/SkillRegeneration).
#include "skill.h"
#include "vec.h"


void SkillRegeneration::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 10;
    rampRate[0] = 5.000018f;
}

Spell *SkillRegeneration::cast(int rank, Creature *c, Point3 at, short heading)
{
    return 0;
}
