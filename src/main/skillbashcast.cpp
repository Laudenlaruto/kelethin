// SkillBash::cast (unit main/SkillBash), on its own: skillbash.cpp declares its own SkillBash class.
#include "spells.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

class AnimationHeader;
class GameObject;
void soundPlaySequence(AnimationHeader *anim, GameObject *obj, float vol);

// Plays the bash sound on the caster and starts the bash spell.
Spell *SkillBash::cast(int rank, Creature *c, Point3 at, short heading)
{
    int level = tweekRank(rank, 0x13);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_bw_bash.anm"), (GameObject *)c, 1.0f);
    SpellBash *s = (SpellBash *)blockAlloc(sizeof(SpellBash));
    if (s != 0)
        new (s) SpellBash(level, c, this);
    return s;
}
