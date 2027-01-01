// SkillHolyStrike::cast (unit main/SkillHolyStrike), on its own.
#include "skillobjects.h"
#include "skill.h"
#include "creature.h"
#include "vec.h"

// Tints the caster gold and starts the holy strike; the caller gets no handle back.
Spell *SkillHolyStrike::cast(int rank, Creature *c, Point3 at, short heading)
{
    c->glow.r2 = 255;
    c->glow.g2 = 200;
    c->glow.r = 255;
    c->glow.g = 200;
    c->glow.b2 = 135;
    c->glow.pad = 64;
    c->glow.b = 135;
    c->glow.a = 64;
    HolyStrike *s = (HolyStrike *)blockAlloc(sizeof(HolyStrike));
    if (s != 0)
        new (s) HolyStrike(heading, rank, at, (GameObject *)c, this);
    return 0;
}
