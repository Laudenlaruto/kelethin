// SpellHarmTouch::attack (unit main/SkillHarmTouch), on its own.
#include "spells.h"
#include "gameobject.h"
#include "creature.h"
#include "particle.h"
#include "skill.h"
#include "vec.h"
#include "balance.h"

void *blockAlloc(int size);
extern ParticleDef harm1, harm2;

inline float randf(Spell *s) { return (float)(int)s->eRand() * 0.0000152587890625f; }

// The smaller of two, by the EE's own instruction like in spellharmtouchrun.cpp.
static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// The touch does its harm: the caster glows green, smoke flies from the points of the target's model away from him, a green light flashes, and
// the damage is that of the rank and up to a fifth more. The spell is over then.
void SpellHarmTouch::attack(GameObject *target, int *least, int *most)
{
    float t = minF(1.0f, left);
    ((Creature *)caster)->glow.a = 0x71;
    int v = (int)(t * 128.0f);
    ((Creature *)caster)->glow.g2 = v;
    ((Creature *)caster)->glow.g = v;
    if (target->flags & 0x20) {
        Creature *c = (Creature *)target;
        for (int i = 0; i < 102; i++) {
            Point3 at, away;
            float spin;
            int n = (int)eRand() % modelGetNmShadowPoints(c->getModel());
            modelGetShadowPos(c->getModel(), &c->animation, c->pos, c->heading, n, &at, &spin, 0, 1.0f);
            away.x = at.x - caster->pos.x;
            away.y = at.y - caster->pos.y;
            away.z = 0.0f;
            away *= 1.0f / sqrtf(dot(away, away));
            away.x *= 53.435116f;
            away.y *= 53.435116f;
            away.z = randf(this) * 0.0f;
            P_AddParticle(&harm1, &at, &away, 0.0f);
            away *= 0.137f;
            P_AddParticle(&harm2, &at, &away, 0.0f);
        }
        new (blockAlloc(sizeof(LightEffect))) LightEffect(c->pos + Point3(0.0f, 0.0f, 73.0f), 83.0f, 218.0f, 73.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 216.0f, 60.0f, 0.5f,
                                           0.365995f);
        *least = spellDamage(skill->evaluateRampAtRank(0, rank, caster), caster);
        *most = *least + (int)(*least * 0.2f * randf(this));
        delete this;
    }
}

// The particles of the unit.
ParticleDef harm1(136, 198, 107, 98, 54, 118, 33, 34, 50.0f, 0.1f, 0.05f, 1, 1, 8, 0);
ParticleDef harm2(163, 127, 92, 135, 59, 7, 3, 58, 10.0f, 2.0f, 5.0f, 2, 1, 6, 0);
