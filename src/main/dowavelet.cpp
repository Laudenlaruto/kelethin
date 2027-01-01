// WaveMaker::doWavelet (main/Prop), on its own.
#include "gameobject.h"
#include "math3d.h"
#include "vec.h"

// Exact (468 of 468) with the max.s helper of explodearrowcollision.cpp, which each function needs a yes for. In retail: max.s f7,f7,f4 with the constant -2 first at 0x0015275C, and rise.z is stored before (0x00152760) and after (0x00152768); with ?:, if and inline functions the first store goes and the operands turn round (458 of 468).
extern ParticleDef waveTrail;
extern ParticleDef waveMainParticle;
extern ParticleDef waveMainAlternate;
extern ParticleDef waveRandomFoam;
void matRot(Matrix33 *a, int axis, short angle);
int worldPerturbWater(_worldHeader *w, Point3 at, float strength, float radius);

// The next random number of an object, 0 to 65535 (as eRand).
inline int roll(GameObject *o)
{
    o->seed = o->seed * 0x19660D + 0x3C6EF35F;
    return o->seed >> 16;
}

inline float chance(GameObject *o) { return roll(o) * (1.0f / 65536.0f); }

// The larger of two, by the EE's own instruction (as in explodearrowcollision.cpp).
static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

inline unsigned short coin(GameObject *o) { return roll(o) & 1; }

// A wavelet at `at`, turned as `turn` says: it pushes the creatures that stand in it, and its water goes round in seven steps, foam above the surface and
// a trail below it.
void WaveMaker::doWavelet(Point3 *at, Matrix33 *turn, int index)
{
    Point3 vel, from, drop, way;
    Point3 arm(0.0f, (chance(this) * 0.372997f + 0.8135015f) * -15.0f, 0.0f);
    Point3 front(0.0f, -1.7572854f, 0.0f);
    matTransform(&way, turn, &front);
    matRot(turn, 0, f754);
    if (!((frameNm + index) & 0xF)) {
        Point3 lo(at->x - 12.0f, at->y - 12.0f, at->z - 60.0f);
        Point3 hi(at->x - 12.0f, at->y + 12.0f, at->z + 10.0f);
        GameObject *found[64];
        objectFindInBox(lo, hi, found, 64);
        for (int i = 0; found[i]; i++) {
            GameObject *o = found[i];
            if (!(o->flags & 0x20))
                continue;
            if (o->flags & 1)
                continue;
            if (at->z - o->pos.z <= 12.0f)
                continue;
            Creature *c = (Creature *)o;
            c->slideSpeed = 82.0f;
            c->hurtDir = iatan2(way.y + (chance(this) - 0.5f) * 0.25f, way.x + (chance(this) - 0.5f) * 0.25f);
        }
    }
    vel.z = 0.0f;
    int step = 0x2BB2;                  // 61 degrees
    for (int angle = 0; angle < 0x10000; angle += step) {
        matTransform(&drop, turn, &arm);
        drop = drop + *at;
        if (drop.z < waterHeight) {
            vel.x = (chance(this) - 0.5f) * 5.0f;
            vel.y = (chance(this) - 0.5f) * 5.0f;
            from.x = drop.x - way.x * 34.0f + (chance(this) - 0.5f) * 36.0f;
            from.y = drop.y - way.y * 34.0f + (chance(this) - 0.5f) * 36.0f;
            from.z = waterHeight;
            P_AddParticle(&waveTrail, &from, &vel, 0.0f);
        } else if (coin(this)) {
            Point3 up(0.0f, 0.0f, -(short)f756 * 15.0f * 0.0005f);
            Point3 rise;
            matTransform(&rise, turn, &up);
            rise += way;
            rise.x += (chance(this) - 0.5f) * 34.399506f;
            rise.y += (chance(this) - 0.5f) * 34.399506f;
            rise.z += (chance(this) - 0.5f) * 34.399506f * 0.333f;
            rise.z = maxF(-2.0f, rise.z);
            if (roll(this) & 0xFF)
                P_AddParticle(&waveMainParticle, &drop, &rise, 0.0f);
            else
                P_AddParticle(&waveMainAlternate, &drop, &rise, 0.0f);
            if (!(roll(this) & 0x1FF)) {
                rise.x = way.x;
                rise.y = way.z;
                rise.z = chance(this) * 10.0f + 2.0f;
                P_AddParticle(&waveRandomFoam, &drop, &rise, 0.0f);
            }
        }
        matRot(turn, 0, step);
    }
    if (!((frameNm + index) & 0x1F)) {
        from.x = at->x - way.x;
        from.y = at->y - way.y;
        from.z = at->z - way.z;
        worldPerturbWater(world, *at, 435.0f, 24.0f);
    }
}
