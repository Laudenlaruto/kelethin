// SpellHarmTouch's constructor (unit main/SkillHarmTouch), on its own: Spell's inlined base constructor is not declared in
// the shared headers in a form that fits (see spellminorhealingctor.cpp).
#include "spells.h"
#include "list.h"

void *lumpFindResource(char *lump, char *name);
struct AnimationHeader;
class GameObject;
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
extern unsigned int syncRandState;

class Creature;
class Skill;

SpellHarmTouch::SpellHarmTouch(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    left = 0.660998f;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_harm.anm"), (GameObject *)c, 1.0f);
}
