// SkillLightningWeapons::cast (unit main/SkillLightningWeapons).
#include "spells.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

// Starts the lightning weapons spell for the caster.
Spell *SkillLightningWeapons::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellLightningWeapons *s = (SpellLightningWeapons *)blockAlloc(sizeof(SpellLightningWeapons));
    if (s != 0)
        new (s) SpellLightningWeapons(rank, c, this);
    return s;
}
