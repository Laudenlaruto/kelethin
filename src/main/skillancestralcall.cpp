// SkillAncestralCall (main/SkillAncestralCall).
#include "spells.h"
#include "skill.h"
#include "vec.h"


void *blockAlloc(int size);

float SpellAncestralCall::getDamageScale()
{
    return skill->evaluateRampAtRank(0, rank) * 0.01f;
}

float SpellAncestralCall::getAttackSpeedScale()
{
    return skill->evaluateRampAtRank(1, rank) * 0.01f;
}

Spell *SkillAncestralCall::cast(int rank, Creature *c, Point3 at, short heading)
{
    int level = tweekRank(rank, 0x14);
    SpellAncestralCall *s = (SpellAncestralCall *)blockAlloc(sizeof(SpellAncestralCall));
    if (s != 0)
        new (s) SpellAncestralCall(level, c, this);
    return s;
}
