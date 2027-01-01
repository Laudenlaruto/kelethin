// SpellFireWeapons::~SpellFireWeapons (unit main/SkillFireWeapons), on its own: Spell's inlined base destructor is not
// declared in the shared headers in a form that fits (same arrangement as spellblesseddtor.cpp).
#include "spells.h"
#include "list.h"
#include "item.h"

void blockFree(void *p);

#include "creature.h"

void lightDeactivate(Light *l);

class Creature;
class Skill;


SpellFireWeapons::~SpellFireWeapons()
{
    lightDeactivate(&light);
}
