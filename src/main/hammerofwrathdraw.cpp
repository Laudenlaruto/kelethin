// HammerOfWrath::msg_draw (unit main/SkillHammerOfWrath), on its own: the HammerOfWrath object is declared only as far as
// its draw uses it (the frost hammer's item description at 0x58, how long it lasts at 0xA8, its three angles at 0xAC).
#include "creature.h"
#include "item.h"
#include "vec.h"
#include "math3d.h"

extern unsigned int asyncRandState;
extern ParticleDef hammerofwrathParticle1;
extern Matrix34 D_00479398;             // the hammer's pose before its angles are applied

void matMakeYPRScale34_ReallySlow(Matrix34 *m, Point3 at, short yaw, short pitch, short roll, float scale);
void modelGetShadowPos(_modelHeader *m, Matrix34 *mat, int index, Point3 *out, float *outF);

static inline int asyncRand()
{
    asyncRandState = asyncRandState * 0x19660D + 0x3C6EF35F;
    return asyncRandState >> 16;
}

#include "hammerofwrath.h"
// NONMATCHING: 240/309 aligned, size 0x4c8 vs 0x4d4. Retail builds the spark direction in a Point3 on the stack (0x100) and
// copies it (0xF0) before scaling into the velocity (0xE0); ours scales in place. The three angle conversions and the
// fade's float registers ($f0/$f2) are also scheduled differently.
// Draws the hammer (its weapon's proxy mesh, with a halo) and, as it runs out of time, throws sparks off the points of its
// shadow: more and faster the closer the end.
// A random point in the unit sphere, from the drawing thread's own generator.
static inline Point3 asyncPoint()
{
    Point3 p;
    do {
        p.x = asyncRand() * 0.0000152587890625f * 2.0f - 1.0f;
        p.y = asyncRand() * 0.0000152587890625f * 2.0f - 1.0f;
        p.z = asyncRand() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (p.x * p.x + p.y * p.y + p.z * p.z > 1.0f);
    return p;
}

// A copy of a, scaled.
static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

// Draws the hammer (its weapon's proxy mesh, with a halo) and, as it runs out of time, throws sparks off its points.
void HammerOfWrath::msg_draw()
{
    int count;
    _modelHeader *model = (_modelHeader *)item::globalItem[item::getProxyMeshId(&weapon)].resource0;
    count = 2;
    _texture *tex = (_texture *)item::globalItem[item::getProxyMeshId(&weapon)].resource1;
    Matrix34 mat = D_00479398;
    Matrix34 turn;
    matMakeYPRScale34_ReallySlow(&turn, pos, yaw, pitch, roll, 1.0f);
    matMul(&mat, &mat, &turn);
    float speed = 0.0f;
    HaloDef halo[2] = {{{0, 0, 168, 100}, 400.0f}, {{60, 60, 0, 100}, 100.0f}};
    modelSetHalo(halo, 2);
    modelDraw(model, tex, 3, pos, &mat, 0, 0, 0, 0);
    int points = modelGetNmShadowPoints(model);
    float t = lifetime * 0.008333333f;
    if (t > 1.0f)
        t = 1.0f;
    if (t < 1.0f) {
        float left = 1.0f - t;
        count = (int)(left * 100.0f) + 2;
        speed = left * 50.0f;
        if (lifetime == 1) {
            speed = 100.0f;
            count = 3000;
        }
    }
    for (int i = 0; i < count; i++) {
        Point3 at;
        float size;
        modelGetShadowPos(model, &mat, asyncRand() % points, &at, &size);
        float spread = size * 1.0e-5f * 35.35f;
        Point3 off((asyncRand() * 0.0000152587890625f - 0.5f) * spread, (asyncRand() * 0.0000152587890625f - 0.5f) * spread, (asyncRand() * 0.0000152587890625f - 0.5f) * spread);
        at += off;
        Point3 vel = times(asyncPoint(), speed);
        P_AddParticle(&hammerofwrathParticle1, &at, &vel, 0.0f);
    }
}
