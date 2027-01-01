// SpellBlessed::~SpellBlessed (unit main/SkillBlessed), on its own: Spell's inlined base destructor is not declared in
// the shared headers in a form that fits (same arrangement as spellundeadshield.cpp).
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "item.h"
#include "particle.h"

void blockFree(void *p);

void lightDeactivate(Light *l);

void lightAdd(Light *l);
extern int frameNm;
extern unsigned int syncRandState;

#include "lightset.h"
#include "insphere.h"

static inline float randFloat(Spell *s) { return (float)(int)s->eRand() * 0.0000152587890625f; }

// Six orbs, a sixth of a turn apart, each with a random way to one side.
SpellBlessed::SpellBlessed(int r, Creature *c, Skill *s) : Spell(r, c, s), light(c->pos, 75, 75, 200, 255, 0.0f, 0.650001f)
{
    rank = r;
    caster = c;
    skill = s;
    expires = frameNm + skill->evaluateRampAtRank(1, rank) * 60;
    int step = 0x10000 / 6;
    for (int i = 0; i < 6; i++) {
        int angle = i * step;
        orbs[i].x = angle;
        orbs[i].y = randFloat(this) * caster->radius * 2.0f;
        orbs[i].z = caster->height * 0.5f + randFloat(this) * (caster->height * 0.5f);
        inSphere(this, &speeds[i]);
        if (i & 1)
            speeds[i].x += 160.0f;
        else
            speeds[i].x -= 160.0f;
    }
    casterPos = caster->pos;
}

// The particles of the unit.
ParticleDef blessedParticle1(150, 150, 150, 150, 105, 105, 253, 0, 7.0f, 0.0f, 0.0f, 3, 0, 8, 0);
ParticleDef blessedParticle2(0, 0, 255, 190, 150, 150, 255, 0, 30.0f, 0.0f, -4.5f, 2, 2, 8, 0);

SpellBlessed::~SpellBlessed()
{
    lightDeactivate(&light);
}
