// SkillDiseaseBolt::cast, SkillDiseaseTrail::cast and SkillCharge::cast (units main/SkillDiseaseBolt,
// main/SkillDiseaseTrail, main/SkillCharge), on their own.
#include "player.h"
#include "skillobjects.h"
#include "spells.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

class GameObject;

Spell *SkillDiseaseShield::cast(int rank, Creature *c, Point3 at, short heading)
{
    c->glow.r2 = -100;
    c->glow.g2 = -100;
    c->glow.b2 = -100;
    c->glow.pad = 0;
    SpellDiseaseShield *s = (SpellDiseaseShield *)blockAlloc(sizeof(SpellDiseaseShield));
    if (s != 0)
        new (s) SpellDiseaseShield(rank, c, this);
    return s;
}

// Turns the caster's glow to a sickly dark and starts the bolt; the caller gets no handle back.
Spell *SkillDiseaseBolt::cast(int rank, Creature *c, Point3 at, short heading)
{
    c->glow.r2 = -100;
    c->glow.g2 = -100;
    c->glow.b2 = -100;
    c->glow.pad = 0;
    DiseaseBolt *s = (DiseaseBolt *)blockAlloc(sizeof(DiseaseBolt));
    if (s != 0)
        new (s) DiseaseBolt(heading, rank, at, (GameObject *)c, this);
    return 0;
}

Spell *SkillDiseaseTrail::cast(int rank, Creature *c, Point3 at, short heading)
{
    c->glow.r2 = -100;
    c->glow.g2 = -100;
    c->glow.b2 = -100;
    c->glow.pad = 0;
    SpellDiseaseTrail *s = (SpellDiseaseTrail *)blockAlloc(sizeof(SpellDiseaseTrail));
    if (s != 0)
        new (s) SpellDiseaseTrail(at, rank, c, this);
    return s;
}

Spell *SkillCharge::cast(int rank, Creature *c, Point3 at, short heading)
{
    SpellCharge *s = (SpellCharge *)blockAlloc(sizeof(SpellCharge));
    SpellCharge *o = s;
    if (s != 0) {
        new (s) SpellCharge(rank, c, this);
        o = s;
    }
    if (o != 0) {
        if (c->flags & 64)
            ((Player *)c)->action = PLAYER_CHARGING;
    }
    return o;
}
