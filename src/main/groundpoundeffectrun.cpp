// GroundPoundEffect::msg_run (main/SkillGroundPound), on its own.
#include "skillbase.h"
#include "gameobject.h"
#include "creature.h"
#include "item.h"
#include "light.h"
#include "particle.h"
#include "vec.h"
#include "balance.h"

float icos(int a);
float isin(int a);
void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void gameSetCameraShake(float amount, bool quiet);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
void objectAddToDeleteList(GameObject *o);
extern unsigned int asyncRandState;
extern ParticleDef dustParticle, groundpoundParticle0, groundpoundParticle1, groundpoundParticle2;
extern ParticleDef splashParticle asm("splashParticle_008D65A0");   // static in the unit, like the two below
extern ParticleDef sparkParticle asm("sparkParticle_008D6500");
extern ParticleDef smokeParticle asm("smokeParticle_008D6550");

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline int asyncRand()
{
    asyncRandState = asyncRandState * 0x19660D + 0x3C6EF35F;
    return asyncRandState >> 16;
}

inline float asyncRandf() { return asyncRand() * 0.0000152587890625f; }

inline Point3 asyncRandomPoint()
{
    Point3 p;
    do {
        p.x = asyncRandf() * 2.0f - 1.0f;
        p.y = asyncRandf() * 2.0f - 1.0f;
        p.z = asyncRandf() * 2.0f - 1.0f;
    } while (p.x * p.x + p.y * p.y + p.z * p.z > 1.0f);
    return p;
}

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// frame counts the frames, inWater tells whether the pound hit water and small whether it only is a small one. The first frame throws up a ring
// of dust, a flash and debris, shakes the camera and hurts the enemies in reach, some of which are stunned and glow; the light fades
// until the effect is deleted after 30 frames.
void GroundPoundEffect::msg_run()
{
    Point3 at, v;
    if (frame == 0) {
        float reach = skill->evaluateRampAtRank(1, rank) * 12;
        if (small)
            reach = 24.0f;
        for (int a = 0; a < 0x10000; a += 400) {
            at.x = pos.x + icos(a) * reach;
            at.y = pos.y + isin(a) * reach;
            at.z = pos.z + 12.0f;
            v.x = (randf(this) - 0.5f) * 12.0f * 0.21577943f;
            v.y = (randf(this) - 0.5f) * 12.0f * 0.21577943f;
            v.z = randf(this) * 12.0f * 2.4941104f;
            P_AddParticle(&dustParticle, &at, &v, 0.0f);
        }
        Point3 front(icos(heading) * 24.0f, isin(heading) * 24.0f, 0.0f);
        front += pos;
        new (blockAlloc(0xBC)) LightEffect(front, 193.0f, 117.0f, 57.0f, -32.0f, 193.0f, 117.0f, 57.0f, -32.0f, 9.0f, 0.0f, 0.8f, 0.3f);
        short a = 0;
        for (int i = 0; i < 60; i++) {
            Point3 dir(icos(a) * 100.0f, isin(a) * 100.0f, asyncRandf() * 20.0f);
            if (reach < 152.0f)
                P_AddParticle(&groundpoundParticle0, &front, &dir, 0.1f);
            else if (reach < 232.0f)
                P_AddParticle(&groundpoundParticle1, &front, &dir, 0.1f);
            else
                P_AddParticle(&groundpoundParticle2, &front, &dir, 0.1f);
            a += 0x444;
        }
        if (!small) {
            int count = 23;
            if (inWater)
                count = 46;
            for (int i = 0; i < count; i++) {
                v.x = (asyncRandf() - 0.5f) * 12.0f * 1.2333333f;
                v.y = (asyncRandf() - 0.5f) * 12.0f * 1.2333333f;
                v.z = asyncRandf() * 12.0f * 3.7999998f;
                if (inWater)
                    P_AddParticle(&splashParticle, &pos, &v, 0.0f);
                else
                    P_AddParticle(&sparkParticle, &pos, &v, 0.0f);
            }
        }
        if (inWater)
            worldPerturbWater(world, pos, 3573.0f, 36.0f);
        else if (!small)
            floorAdd(pos, asyncRand(), 12.0f, 9, 0);
        if (!small)
            gameSetCameraShake(rank * 0.714993f + 5.0f, false);
        GameObject *found[512];
        Point3 lo(pos.x - reach, pos.y - reach, pos.z - reach);
        Point3 hi(pos.x + reach, pos.y + reach, pos.z + reach);
        objectFindInBox(lo, hi, found, 512);
        for (int i = 0; found[i]; i++) {
            if (source.first && ((Creature *)source.first->object)->isEnemy(found[i]) && dist2D(&pos, &found[i]->pos) < reach + found[i]->radius) {
                int least, most;
                skill->getRampDamage(0, rank, 0.2f, 0, &least, &most);
                least = strengthDamage(least, source.first->object);
                most = strengthDamage(most, source.first->object);
                gameAttackResolver(found[i], (GameObject *)source.first->object, least, most, 100000, 0, 0, 0x80100, 0, false);
                Creature *c = (Creature *)found[i];
                if ((c->flags & 0x20) && c->hitPoints >= 0.0f) {
                    if ((int)(eRand() % 100 + 1) > 100 - skill->evaluateRampAtRank(2, rank)) {
                        c->stun(skill->evaluateRampAtRank(3, rank) * 60);
                        c->glow.r = c->glow.r2 = 90;
                        c->glow.g = c->glow.g2 = 150;
                        c->glow.b = c->glow.b2 = 150;
                        c->glow.a = 100;
                    }
                }
            }
        }
    } else if (frame == 30) {
        objectAddToDeleteList(this);
    }
    if (!inWater && !small && frame < 4) {
        v = asyncRandomPoint() * 3.0f;
        P_AddParticle(&smokeParticle, &pos, &v, 0.0f);
    }
    if (inWater) {
        at.x = pos.x + (asyncRandf() - 0.5f) * 50.0f;
        at.y = pos.y + (asyncRandf() - 0.5f) * 50.0f;
        at.z = pos.z - 36.0f;
        worldPerturbWater(world, at, 3516.0f, 5.0f);
    }
    lightSetRadius(&light, glowRadius);
    glowRadius -= 3.8957685f;
    if (glowRadius < 0.0f)
        glowRadius = 0.0f;
    frame++;
}
