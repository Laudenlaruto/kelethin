// SpellHateEffect's constructor (unit main/Innoruuk), on its own: Spell's inlined base constructor is not declared in the
// shared headers in a form that fits (see spellminorhealingctor.cpp).
#include "spells.h"
#include "list.h"
#include "item.h"
#ifdef FAYDARK_PC
#include "creature.h"
#endif

extern unsigned int syncRandState;
extern int frameNm;

class Creature;
class GameObject;
class Skill;

// match.py: 54/66 identical and aligned. Left: retail keeps `sec` in s1 and the caster in s2 (we swap them), which also
// moves the `sw caster,12` / `sw zero,8` pair of the inlined Spell constructor.
SpellHateEffect::SpellHateEffect(int sec, int pow, Creature *c, GameObject *t, Skill *skill) : Spell(pow, c, 0)
{
    if (t)
        listOnewayLink(&target, LINKS(t), t);
    if (c)
        listOnewayLink(&source, LINKS(c), c);
    seconds = sec;
    endFrame = frameNm + sec * 60;
    power = pow;
    hateSkill = skill;
}
