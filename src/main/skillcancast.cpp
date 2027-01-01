// canCast of the skills that refuse a second copy of their spell. (skill.h redeclares Spell, which creature.h owns,
// so the skill classes are declared here by the one method they define.)
#include "skill.h"
#include "spells.h"
#include "creature.h"

#include "player.h"


// The trail can't be cast while one is already running.
int SkillDiseaseTrail::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellDiseaseTrail));
}

// Neither can the shield.
int SkillDiseaseShield::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellDiseaseShield));
}

int SkillFireFlares::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellFireFlares));
}

int SkillBlessed::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellBlessed));
}

int SkillAncestralCall::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellAncestralCall));
}

int SkillLightningWeapons::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellLightningWeapons));
}

int SkillFireWeapons::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellFireWeapons));
}

int SkillColdWeapons::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellColdWeapons));
}

int SkillCriticalHit::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellCriticalHit));
}

int SkillUndeadShield::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellUndeadShield));
}

int SkillHammerOfWrath::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellHammerOfWrath));
}

int SkillRangerCriticalHit::canCast(Creature *c)
{
    return !c->checkIfSpellIsRunning(typeid(SpellRangerCriticalHit));
}
