// SkillConvertEnemy::cast (main/SkillConvertEnemy).
#include "skill.h"
#include "spells.h"
#include "vec.h"

Spell *SkillConvertUndead::cast(int rank, Creature *c, Point3 at, short heading)
{
    ListHead list;
    return new (blockAlloc(sizeof(SpellConvertUndead))) SpellConvertUndead(rank, c, this);
}

Spell *SkillConvertEnemy::cast(int rank, Creature *c, Point3 at, short heading)
{
    ListHead list;
    return new (blockAlloc(sizeof(SpellConvertEnemy))) SpellConvertEnemy(rank, c, this);
}
