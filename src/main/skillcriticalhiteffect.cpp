// runEffect of SpellCriticalHit and SpellRangerCriticalHit (units main/SkillCriticalHit, main/SkillRangerCriticalHit).
// Like skillcancast.cpp it includes creature.h, which owns Spell, so the spells are declared here by the one method
// they define.
#include "spells.h"
#include "creature.h"

// Tints the caster's glow dark blue.
void SpellCriticalHit::runEffect(Creature *c)
{
    c->glow.r = c->glow.r2 = 0x44;
    c->glow.g = c->glow.g2 = 14;
    c->glow.b = c->glow.b2 = 24;
    c->glow.pad = c->glow.a = 64;
}

void SpellRangerCriticalHit::runEffect(Creature *c)
{
    c->glow.r = c->glow.r2 = 0;
    c->glow.g = c->glow.g2 = 0;
    c->glow.b = c->glow.b2 = 0x17;
    c->glow.pad = c->glow.a = 64;
}
