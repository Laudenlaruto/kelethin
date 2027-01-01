// SpellBlessed::run (unit main/SkillBlessed), on its own: the skill virtuals and the spell's layout are declared by what is used (same
// arrangement as spellblesseddtor.cpp).
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "item.h"
#include "vec.h"
#include "insphere.h"

struct ParticleDef;
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float f);
void P_FaceSprite(Point3 at, float size, float spin, int r, int g, int b, int a, _texture *tex, short blend, int layer);
void blockFree(void *p);
float icos(int a);
float isin(int a);
extern int frameNm;
extern _texture *haloTexture5;
extern ParticleDef blessedParticle1, blessedParticle2;

void lightUpdatePosition(Light *l);

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// Up to six orbs circle the caster, one per value of the rank, and shed sparks; the caster and the light around him glow.
void SpellBlessed::run(Point3 p, short heading)
{
    if (frameNm < expires) {
        float wave = isin(frameNm * 1000);
        *(Point3 *)&light.x = caster->pos;
        lightUpdatePosition(&light);
        lightSetRadius(&light, (rank + 66) + wave * 10.0f);
        int white = (int)(wave * 49.0f + 75.0f);
        int blue = (int)(wave * 49.0f + 200.0f);
        int alpha = (int)(wave * 5.0f + 15.0f);
        caster->glow.r2 = caster->glow.r = white;
        caster->glow.g2 = caster->glow.g = white;
        caster->glow.b2 = caster->glow.b = blue;
        caster->glow.pad = caster->glow.a = alpha;
        int count = skill->evaluateRampAtRank(2, rank);
        if (count > 6)
            count = 6;
        for (int i = 0; i < count; i++) {
            Point3 v, start, push;
            inSphere(this, &push);
            push *= 0.119992f;
            speeds[i] += push;
            speeds[i] *= 0.850002f;
            if (i & 1)
                speeds[i].x += 160.0f;
            else
                speeds[i].x -= 160.0f;
            orbs[i] += speeds[i];
            if (orbs[i].y > caster->radius * 2.0f)
                orbs[i].y = caster->radius * 2.0f;
            if (orbs[i].y < 0.0f)
                orbs[i].y = 0.0f;
            if (orbs[i].z > caster->height)
                orbs[i].z = caster->height;
            if (orbs[i].z < caster->height * 0.5f)
                orbs[i].z = caster->height * 0.5f;
            Point3 at;
            at.x = icos((int)orbs[i].x) * ((orbs[i].y + caster->radius) * 0.999753f);
            at.y = isin((int)orbs[i].x) * ((orbs[i].y + caster->radius) * 0.999753f);
            at.z = orbs[i].z;
            at += caster->pos;
            int grey = (int)(wave * 40.0f + 50.0f);
            P_FaceSprite(at, 0.0f, 4000.0f, grey, grey, (int)(wave * 40.0f + 100.0f), grey, haloTexture5, 0, 2);
            for (int k = 0; k < 6; k++) {
                inSphere(this, &v);
                v *= 0.4f;
                inSphere(this, &start);
                start *= 2.000033f;
                start += at;
                P_AddParticle(&blessedParticle1, &start, &v, 0.0f);
            }
            for (int k = 0; k < 4; k++) {
                inSphere(this, &v);
                v *= 6.05795f;
                inSphere(this, &start);
                start *= 1.999971f;
                start += at;
                P_AddParticle(&blessedParticle2, &start, &v, 0.0f);
            }
        }
    } else {
        delete this;
    }
}
