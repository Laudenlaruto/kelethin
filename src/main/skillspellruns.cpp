// SpellSummonSkeleton::run and SpellHammerOfWrath::run (units main/SkillSummonSkeleton, main/SkillHammerOfWrath). Like
// skillcancast.cpp it includes creature.h, which owns Spell, so the spells are declared here by what they define.
#include "spells.h"
#include "creature.h"
#include "vec.h"


void SpellSummonSkeleton::run(Point3 p, short heading)
{
    if (skeleton.first == 0)
        delete this;
}

void SpellHammerOfWrath::run(Point3 p, short heading)
{
    if (victims.first == 0)
        delete this;
}
