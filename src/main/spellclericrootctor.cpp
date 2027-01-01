// SpellClericRoot::SpellClericRoot and ::~SpellClericRoot (unit main/SkillClericRoot), on their own: same arrangement as
// spellrootctor.cpp.
#include "skillbase.h"
#include "spells.h"
#include "list.h"
#include "item.h"

void blockFree(void *p);
int P_CreateParticleSystem();
void P_DeleteParticleSystem(int id);
extern unsigned int syncRandState;

class Creature;

SpellClericRoot::SpellClericRoot(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    phase = 0;
    particles = P_CreateParticleSystem();
    length = skill->evaluateRampAtRank(1, rank);
}

SpellClericRoot::~SpellClericRoot()
{
    P_DeleteParticleSystem(particles);
}
