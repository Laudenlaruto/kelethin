// SpellMinorHealing's constructor (unit main/SkillMinorHealing), on its own: Spell's inlined base constructor and the
// Skill virtuals are not declared in the shared headers in a form that fits (see spellundeadshield.cpp).
#include "gameobject.h"
#include "net.h"
#include "player.h"
#include "list.h"
#include "item.h"

void *blockAlloc(int size);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
extern unsigned int syncRandState;

SpellMinorHealing::SpellMinorHealing(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_heal.anm"), (GameObject *)caster, 1.0f);
    target = (Player *)c;
    new (blockAlloc(sizeof(GlowingShaft))) GlowingShaft(caster->pos, 0x5A, 0xFA, 200, 100);
    age = 0;
    healPerFrame = player[target->slot].hpv.maxHp * skill->evaluateRampAtRank(0, rank) * 0.01f * 0.016666666f;
}
