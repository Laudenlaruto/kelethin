// ParticleMorphEffect::msg_run (main/Prop), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

extern ParticleDef morpheffectParticle1;
extern ParticleDef morpheffectParticle2;
void objectRemoveFromGrid(GameObject *o);

// The next random number of an object, 0 to 65535 (as eRand).
inline int roll(GameObject *o)
{
    o->seed = o->seed * 0x19660D + 0x3C6EF35F;
    return o->seed >> 16;
}

// A direction by chance: a point of the unit ball, with the chance of the object.
inline Point3 randomInBall(GameObject *o)
{
    float x, y, z;
    do {
        x = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
        y = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
        z = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (x * x + y * y + z * z > 1.0f);
    Point3 v;
    v.z = z;
    v.y = y;
    v.x = x;
    return v;
}

// Both glows of a creature get the same colour, a part of it.
inline void glowBoth(Creature *c, float part)
{
    c->glow.r = c->glow.r2 = (short)(part * 220.0f);
    c->glow.g = c->glow.g2 = (short)(part * 20.0f);
    c->glow.b = c->glow.b2 = 0;
    c->glow.a = c->glow.pad = (short)(part * 250.0f);
}

// One creature becomes another (f54 becomes f58) in 150 frames. For the first 100 the old one begins to glow and sparks fly from it to the new one; from 50
// on the new one stands there too, both glow in full and burst into sparks; then the old one goes and the glow of the new one fades.
void ParticleMorphEffect::msg_run()
{
    if (frameNm < f4C) {
        if ((float)(frameNm - f50) < 99.999993f) {
            float part = (float)(frameNm - f50) * 0.020000002f;
            if (part > 1.0f)
                part = 1.0f;
            glowBoth(f54, part);
            int n = modelGetNmShadowPoints(f54->getModel());
            int m = modelGetNmShadowPoints(f58->getModel());
            for (int i = 0; i < 20; i++) {
                Point3 from, to, vel;
                modelGetShadowPos(f54->getModel(), &f54->animation, f54->pos, f54->heading, roll(this) % n, &from, 0, 0, f54->speedScale);
                modelGetShadowPos(f58->getModel(), &f58->animation, f58->pos, f58->heading, roll(this) % m, &to, 0, 0, f58->speedScale);
                vel = to - from;
                vel.x *= 0.268997f;
                vel.y *= 0.268997f;
                vel.z *= 0.268997f;
                P_AddParticle(&morpheffectParticle1, &from, &vel, 0.0f);
            }
        }
        if ((float)(frameNm - f50) < 99.999993f && (float)(frameNm - f50) > 49.999997f) {
            objectUpdateInGrid(f58);
            f58->processing &= ~8;
            int n = modelGetNmShadowPoints(f54->getModel());
            int m = modelGetNmShadowPoints(f58->getModel());
            for (int i = 0; i < 20; i++) {
                Point3 from, to, vel;
                modelGetShadowPos(f54->getModel(), &f54->animation, f54->pos, f54->heading, roll(this) % n, &from, 0, 0, f54->speedScale);
                modelGetShadowPos(f58->getModel(), &f58->animation, f58->pos, f58->heading, roll(this) % m, &to, 0, 0, f58->speedScale);
                vel = randomInBall(this) * 16.0f;
                P_AddParticle(&morpheffectParticle2, &from, &vel, 0.0f);
                P_AddParticle(&morpheffectParticle2, &to, &vel, 0.0f);
            }
            glowBoth(f54, 1.0f);
            glowBoth(f58, 1.0f);
        }
        if ((float)(frameNm - f50) > 99.999993f) {
            float part = 1.0f - ((float)(frameNm - f50) - 99.999993f) * 0.020000002f;
            if (part < 0.0f)
                part = 0.0f;
            glowBoth(f58, part);
            objectRemoveFromGrid(f54);
            f54->processing |= 8;
        }
    } else {
        delete this;
    }
}
