// SkillUndeadShield::cast (unit main/SkillUndeadShield), on its own.
#include "spells.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

Spell *SkillUndeadShield::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellUndeadShield *s = (SpellUndeadShield *)blockAlloc(sizeof(SpellUndeadShield));
    if (s != 0)
        new (s) SpellUndeadShield(rank, c, this);
    return s;
}
