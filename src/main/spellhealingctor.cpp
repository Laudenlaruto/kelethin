// SpellHealing's constructor (unit main/SkillHealing), on its own: Spell's inlined base constructor and the
// Skill virtuals are not declared in the shared headers in a form that fits (see spellminorhealingctor.cpp).
#include "gameobject.h"
#include "net.h"
#include "player.h"
#include "list.h"
#include "item.h"

void *blockAlloc(int size);
int P_CreateParticleSystem();
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
extern unsigned int syncRandState;

// An orange shaft of light on the caster and a particle system; the heal per frame is a fraction of the target's hp.
SpellHealing::SpellHealing(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_heal.anm"), (GameObject *)caster, 1.0f);
    target = (Player *)c;
    new (blockAlloc(sizeof(GlowingShaft))) GlowingShaft(caster->pos, 0x5A, 0xFA, 200, 100);
    particles = P_CreateParticleSystem();
    age = 0;
    float base;
    healPerFrame = (base = player[target->slot].hpv.maxHp * 0.0166502f) * (skill->evaluateRampAtRank(0, rank) * 0.01f);
}
