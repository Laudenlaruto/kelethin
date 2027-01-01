// SpellHornOmenEffect::SpellHornOmenEffect and ::~SpellHornOmenEffect (unit main/SpellHornOmenEffect), on their own: same arrangement as
// spellclericrootctor.cpp.
#include "skillbase.h"
#include "spells.h"
#include "list.h"
#include "item.h"

void blockFree(void *p);
extern int frameNm;
int P_CreateParticleSystem();
void P_DeleteParticleSystem(int id);
extern unsigned int syncRandState;

class Creature;

SpellHornOmenEffect::SpellHornOmenEffect(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    rank = r;
    caster = c;
    skill = s;
    particles = P_CreateParticleSystem();
    endFrame = frameNm + 0x258;
}

SpellHornOmenEffect::~SpellHornOmenEffect()
{
    P_DeleteParticleSystem(particles);
}

