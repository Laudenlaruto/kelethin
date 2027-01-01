// SpellRoot::SpellRoot and ::~SpellRoot (unit main/SkillRoot), on their own: the skill virtuals and the spell's layout are
// declared by what is used (same arrangement as spellfireweaponsctor.cpp).
#include "skillbase.h"
#include "spells.h"
#include "list.h"
#include "item.h"

void blockFree(void *p);
int P_CreateParticleSystem();
void P_DeleteParticleSystem(int id);
extern unsigned int syncRandState;

class Creature;

SpellRoot::SpellRoot(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    phase = 0;
    particles = P_CreateParticleSystem();
    length = skill->evaluateRampAtRank(1, rank);
}

SpellRoot::~SpellRoot()
{
    P_DeleteParticleSystem(particles);
}
