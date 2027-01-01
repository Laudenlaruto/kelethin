// SpellHolyShield's constructor (unit main/SkillHolyShield), on its own for the same reasons as spellminorhealingctor.cpp.
#include "gameobject.h"
#include "player.h"
#include "list.h"
#include "item.h"

void *blockAlloc(int size);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
int P_CreateParticleSystem(void);
extern unsigned int syncRandState;

SpellHolyShield::SpellHolyShield(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_hshield.anm"), (GameObject *)caster, 1.0f);
    new (blockAlloc(sizeof(GlowingShaft))) GlowingShaft(caster->pos, 0x5A, 0x56, 0x7E, 0xFA);
    flashWait = 0;
    age = 0;
    duration = skill->evaluateRampAtRank(1, rank);
    particles = P_CreateParticleSystem();
}
