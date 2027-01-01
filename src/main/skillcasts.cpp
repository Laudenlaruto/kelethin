// Skill::cast bodies that only allocate and start their spell (units main/SkillColdWeapons, SkillFireWeapons,
// SkillConeOfFrost).
#include "spells.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

Spell *SkillCyclone::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellCyclone *s = (SpellCyclone *)blockAlloc(sizeof(SpellCyclone));
    if (s != 0)
        new (s) SpellCyclone(rank, c, this);
    return s;
}

Spell *SkillHarmTouch::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellHarmTouch *s = (SpellHarmTouch *)blockAlloc(sizeof(SpellHarmTouch));
    if (s != 0)
        new (s) SpellHarmTouch(rank, c, this);
    return s;
}

Spell *SkillFireFlares::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellFireFlares *s = (SpellFireFlares *)blockAlloc(sizeof(SpellFireFlares));
    if (s != 0)
        new (s) SpellFireFlares(rank, c, at, this);
    return s;
}

Spell *SkillCriticalHit::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellCriticalHit *s = (SpellCriticalHit *)blockAlloc(sizeof(SpellCriticalHit));
    if (s != 0)
        new (s) SpellCriticalHit(rank, c, this);
    return s;
}

Spell *SkillConeOfFire::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellConeOfFire *s = (SpellConeOfFire *)blockAlloc(sizeof(SpellConeOfFire));
    if (s != 0)
        new (s) SpellConeOfFire(rank, c, this);
    return s;
}

Spell *SkillRangerCriticalHit::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellRangerCriticalHit *s = (SpellRangerCriticalHit *)blockAlloc(sizeof(SpellRangerCriticalHit));
    if (s != 0)
        new (s) SpellRangerCriticalHit(rank, c, this);
    return s;
}

Spell *SkillWizardBeam::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellWizardBeam *s = (SpellWizardBeam *)blockAlloc(sizeof(SpellWizardBeam));
    if (s != 0)
        new (s) SpellWizardBeam(rank, c, this);
    return s;
}

Spell *SkillHolyShield::cast(int rank, Creature *c, Point3 at, short heading)
{
    int level = tweekRank(rank, 0x14);
    SpellHolyShield *s = (SpellHolyShield *)blockAlloc(sizeof(SpellHolyShield));
    if (s != 0)
        new (s) SpellHolyShield(level, c, this);
    return s;
}

Spell *SkillHealing::cast(int rank, Creature *c, Point3 at, short heading)
{
    int level = tweekRank(rank, 14);
    SpellHealing *s = (SpellHealing *)blockAlloc(sizeof(SpellHealing));
    if (s != 0)
        new (s) SpellHealing(level, c, this);
    return s;
}

Spell *SkillShieldBash::cast(int rank, Creature *c, Point3 at, short heading)
{
    int level = tweekRank(rank, 0);
    SpellShieldBash *s = (SpellShieldBash *)blockAlloc(sizeof(SpellShieldBash));
    if (s != 0)
        new (s) SpellShieldBash(level, c, this);
    return s;
}

Spell *SkillColdWeapons::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellColdWeapons *s = (SpellColdWeapons *)blockAlloc(sizeof(SpellColdWeapons));
    if (s != 0)
        new (s) SpellColdWeapons(rank, c, this);
    return s;
}

Spell *SkillFireWeapons::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellFireWeapons *s = (SpellFireWeapons *)blockAlloc(sizeof(SpellFireWeapons));
    if (s != 0)
        new (s) SpellFireWeapons(rank, c, this);
    return s;
}

Spell *SkillConeOfFrost::cast(int rank, Creature *c, Point3 at, short heading)
{
    int level = tweekRank(rank, 1);
    SpellConeOfFrost *s = (SpellConeOfFrost *)blockAlloc(sizeof(SpellConeOfFrost));
    if (s != 0)
        new (s) SpellConeOfFrost(level, c, this);
    return s;
}
