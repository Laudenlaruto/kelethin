// SkillBlessed::cast (unit main/SkillBlessed). Like skillcancast.cpp it includes creature.h, which owns Spell, so the
// skill and the spell are declared here by what is used.
#include "skill.h"
#include "spells.h"
#include "creature.h"
#include "vec.h"

void *blockAlloc(int size);

class Skill;

// Does nothing while a blessing is already running; otherwise tints the caster and starts one.
Spell *SkillBlessed::cast(int rank, Creature *c, Point3 at, short heading)
{
    if (c->checkIfSpellIsRunning(typeid(SpellBlessed)))
        return 0;
    c->glow.r2 = c->glow.r = 75;
    c->glow.g2 = c->glow.g = 75;
    c->glow.b2 = c->glow.b = 200;
    c->glow.pad = c->glow.a = 15;
    SpellBlessed *s = (SpellBlessed *)blockAlloc(sizeof(SpellBlessed));
    if (s != 0)
        new (s) SpellBlessed(rank, c, (Skill *)this);
    return s;
}
