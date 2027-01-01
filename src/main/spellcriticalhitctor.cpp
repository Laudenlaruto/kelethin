// SpellCriticalHit::SpellCriticalHit (unit main/SkillCriticalHit), on its own: the skill virtuals and the spell's layout
// are declared by what is used (same arrangement as spellfireweaponsctor.cpp).
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "item.h"

int P_CreateParticleSystem();
extern unsigned int syncRandState;

void lightAdd(Light *l);

#include "lightset.h"

SpellCriticalHit::SpellCriticalHit(int r, Creature *c, Skill *s) : Spell(r, c, s),
      light(c->pos, 255, 0, 0, 0, 120.0f, 0)
{
    age = skill->evaluateRampAtRank(2, rank);
    particles = P_CreateParticleSystem();
}
