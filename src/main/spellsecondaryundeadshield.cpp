// SpellSecondaryUndeadShield's constructor and destructor (unit main/SkillUndeadShield), on their own.
#include "spells.h"

int P_CreateParticleSystem();
void P_DeleteParticleSystem(int id);
extern int frameNm;

SpellSecondaryUndeadShield::SpellSecondaryUndeadShield(int p, float seconds, Creature *caster) : Spell(0, caster, 0)
{
    frames = (int)(frameNm + seconds * 60.0f);
    power = p;
    particles = P_CreateParticleSystem();
}

SpellSecondaryUndeadShield::~SpellSecondaryUndeadShield()
{
    P_DeleteParticleSystem(particles);
}
