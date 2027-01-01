// SkillHammerOfWrath::cast (unit main/SkillHammerOfWrath), on its own.
#include "skill.h"
#include "spells.h"
#include "skillobjects.h"
#include "vec.h"

// Inlined here; its out-of-line copy is in spellhammerofwrathctor.cpp.
inline SpellHammerOfWrath::SpellHammerOfWrath(int r, Creature *c, Skill *s, GameObject *target) : Spell(r, c, s)
{
    ListHead *v = &victims;
    v->first = 0;
    if (target)
        listOnewayLink(v, LINKS(target), target);
}

// Flashes the caster gold, drops a shaft of light and a light, and sends a hammer down.
Spell *SkillHammerOfWrath::cast(int rank, Creature *c, Point3 at, short heading)
{
    c->glow.r = c->glow.r2 = -100;
    c->glow.g = c->glow.g2 = -100;
    c->glow.b = c->glow.b2 = -100;
    c->glow.a = c->glow.pad = 0;
    new (blockAlloc(sizeof(GlowingShaft))) GlowingShaft(at, 0x5A, 0x56, 0x7E, 0xFA);
    new (blockAlloc(sizeof(LightEffect))) LightEffect(at + Point3(0.0f, 0.0f, 36.0f), 0.0f, 155.0f, 255.0f, -96.0f, 0.0f, 0.0f, 0.0f,
                                       0.0f, 180.0f, 144.0f, 0.0f, 1.0f, 0, 0);
    HammerOfWrath *h = new (blockAlloc(sizeof(HammerOfWrath))) HammerOfWrath(at + Point3(0.0f, 0.0f, 60.0f), heading, (GameObject *)c, rank, this);
    if (h)
        return new (blockAlloc(sizeof(SpellHammerOfWrath))) SpellHammerOfWrath(rank, c, this, (GameObject *)h);
    return 0;
}
