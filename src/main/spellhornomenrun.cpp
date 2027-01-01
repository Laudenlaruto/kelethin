// SpellHornOmenEffect::run (unit main/SpellHornOmenEffect), on its own: the effect is declared here by what it uses.
#include "spells.h"
#include "creature.h"
#include "vec.h"
#include "insphere.h"

struct Matrix33;
extern int frameNm;
extern ParticleDef hornomenParticle1;
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void modelGetShadowPos(_modelHeader *m, AnimationState *anim, Point3 at, short heading, int index, Point3 *out, float *outF,
                       Matrix33 *outM, float scale);

// Marks the caster with the omen for ten seconds: its glow comes up over the first 140 frames while sparks, thinning out
// towards the start, gather on the points of its model; after that it glows steadily with 150 sparks a frame.
void SpellHornOmenEffect::run(Point3 p, short heading)
{
    if (frameNm < endFrame) {
        float age = frameNm - endFrame + 0x258;
        if (age < 140.0f) {
            float t = age * 0.007142857f;
            int r = t * 225.0f;
            int g = t * 20.0f;
            int a = t * 100.0f;
            ((Creature *)caster)->glow.r2 = ((Creature *)caster)->glow.r = r;
            ((Creature *)caster)->glow.g2 = ((Creature *)caster)->glow.g = g;
            ((Creature *)caster)->glow.b2 = ((Creature *)caster)->glow.b = 0;
            ((Creature *)caster)->glow.pad = ((Creature *)caster)->glow.a = a;
            Matrix34 m;
            matMakeTransYaw(&m, caster->pos, caster->heading);
            P_SetParticleSystemMatrix(particles, &m);
            P_OpenParticleSystem(particles);
            int n = modelGetNmShadowPoints(((Creature *)caster)->getModel());
            if (n) {
                Point3 at;
                Point3 vel;
                Point3 zero(0.0f, 0.0f, 0.0f);
                for (int i = 0; i < t * 150.0f; i++) {
                    modelGetShadowPos(((Creature *)caster)->getModel(), &((Creature *)caster)->animation, zero, 0,
                                      (int)eRand() % n, &at, 0, 0, 1.0f);
                    at += randomPoint(this) * 3.000787f;
                    vel = randomPoint(this) * 30.000292f;
                    P_AddParticle(&hornomenParticle1, &at, &vel, 0.0f);
                }
            }
        } else {
            ((Creature *)caster)->glow.r2 = ((Creature *)caster)->glow.r = 225;
            ((Creature *)caster)->glow.g2 = ((Creature *)caster)->glow.g = 20;
            ((Creature *)caster)->glow.b2 = ((Creature *)caster)->glow.b = 0;
            ((Creature *)caster)->glow.pad = ((Creature *)caster)->glow.a = 100;
            Matrix34 m;
            matMakeTransYaw(&m, caster->pos, caster->heading);
            P_SetParticleSystemMatrix(particles, &m);
            P_OpenParticleSystem(particles);
            int n = modelGetNmShadowPoints(((Creature *)caster)->getModel());
            if (n) {
                Point3 at;
                Point3 vel;
                Point3 zero(0.0f, 0.0f, 0.0f);
                for (int i = 0; i < 150; i++) {
                    modelGetShadowPos(((Creature *)caster)->getModel(), &((Creature *)caster)->animation, zero, 0,
                                      (int)eRand() % n, &at, 0, 0, 1.0f);
                    at += randomPoint(this) * 3.000787f;
                    vel = randomPoint(this) * 30.000292f;
                    P_AddParticle(&hornomenParticle1, &at, &vel, 0.0f);
                }
            }
        }
        P_CloseParticleSystem(particles);
    } else {
        delete this;
    }
}

// The particles of the unit.
#include "particle.h"
ParticleDef hornomenParticle1(225, 20, 0, 255, 115, 10, 0, 255, 20.0f, 0.0f, 1.0f, 0, 2, 15, 0);
