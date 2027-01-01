// SpellClericRoot::run (unit main/SkillClericRoot), on its own: the spell is declared here by what it defines.
#include "spells.h"
#include "creature.h"
#include "vec.h"
#include "insphere.h"

extern int frameNm;
extern unsigned int syncRandState;
extern ParticleDef clericroots;
extern ParticleDef miss_008D8330;
extern ParticleDef magic_008D82E0;
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);

#include "skill.h"

// A random number between -0.5 and 0.5.
static inline float randomCentered(Spell *o) { return (int)o->eRand() * 0.0000152587890625f + -0.5f; }

// A copy of a, scaled.
static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

// Magic gathers at the target's feet. Once it has, there is a chance by rank that the target is held for the spell's length
// (its glow turns green) and roots grow from its model until the spell ends.
void SpellClericRoot::run(Point3 p, short heading)
{
    Point3 at, vel;
    float size;
    age += 0.01666666667f;
    switch (phase) {
    case 0: {
        Matrix34 m;
        matMakeTransYaw(&m, ((Creature *)caster)->pos, ((Creature *)caster)->heading);
        P_OpenParticleSystem(particles);
        P_SetParticleSystemMatrix(particles, &m);
        for (int i = 0; i < 7; i++) {
            at.x = randomCentered(this) * ((Creature *)caster)->radius * 1.24898494f;
            at.y = randomCentered(this) * ((Creature *)caster)->radius * 1.24898494f;
            at.z = ((Creature *)caster)->height + 12.0f;
            vel = Point3(0.0f, 0.0f, -76.0f);
            P_AddParticle(&magic_008D82E0, &at, &vel, 0.0f);
        }
        P_CloseParticleSystem(particles);
        if (age > 0.518994f) {
            if ((int)(syncRand() % 100U) + 1 < skill->evaluateRampAtRank(2, rank)) {
                Creature *c = ((Creature *)caster);
                c->glow.r = c->glow.r2 = 4;
                c->glow.g = c->glow.g2 = 0x5C;
                c->glow.b = c->glow.b2 = 0;
                c->glow.pad = c->glow.a = 0x51;
                c->stateTimer = length * 60;
                phase++;
            } else {
                at.x = ((Creature *)caster)->pos.x;
                at.y = ((Creature *)caster)->pos.y;
                at.z = ((Creature *)caster)->pos.z + ((Creature *)caster)->height;
                for (int i = 0; i < 100; i++) {
                    vel = times(randomPoint(this), 21.0f);
                    P_AddParticle(&miss_008D8330, &at, &vel, 0.0f);
                }
                delete this;
                return;
            }
        }
        break;
    }
    case 1: {
        int n = modelGetNmShadowPoints(caster->getModel());
        for (int i = 0; i < 22; i++) {
            modelGetShadowPos(caster->getModel(), &((Creature *)caster)->animation, ((Creature *)caster)->pos, ((Creature *)caster)->heading, (int)eRand() % n, &at, &size, 0, 1.0f);
            vel = times(randomPoint(this), 0.0f);
            P_AddParticle(&clericroots, &at, &vel, 0.0f);
        }
        break;
    }
    }
    if (age - 0.518994f > length)
        delete this;
}
