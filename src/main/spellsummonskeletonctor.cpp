// SpellSummonSkeleton's constructor (unit main/SkillSummonSkeleton), on its own: Spell's inlined base constructor is not
// declared in the shared headers in a form that fits (same arrangement as spellconvertundeadctor.cpp).
#include "player.h"
#include "list.h"
#include "vec.h"

// The spell keeps the skeleton it was made for.
SpellSummonSkeleton::SpellSummonSkeleton(int r, Creature *c, Skill *s, Creature *minion) : Spell(r, c, s)
{
    if (minion)
        listOnewayLink(&skeleton, LINKS(minion), minion);
}
