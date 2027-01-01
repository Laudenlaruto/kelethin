// fxRunWeapon (main/GutChunk), on its own.
#define FXWEAPON_RUN            // the fields of fxWeaponState in fx.h
#include "math3d.h"
#include "creature.h"
#include "gameobject.h"
#include "particle.h"
#include "model.h"
#include "vec.h"
#include "fx.h"

extern int levelFlags;
extern int g_BloodLevel;
extern int frameNm;
extern unsigned int eRandState;
extern ParticleDef lightningSwordParticle;
extern ParticleDef iceSwordParticle;
extern ParticleDef newIceSwordParticle1;
extern ParticleDef newIceSwordParticle2;
extern ParticleDef newFlameSwordParticle1;
extern ParticleDef newFlameSwordParticle2;
extern ParticleDef newFlameSwordParticle3;
extern ParticleDef particleWeaponBlood;
extern ParticleDef particleWeaponEcto;
extern ParticleDef particleWeaponSlime;
void addEffect(int kind, Point3 at);
void matIdent(Matrix34 *m);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void modelGetAttachmentMatrix(_modelHeader *m, AnimationState *anim, int n, Matrix34 *out, float scale);
void modelGetWeaponTrailPos(_modelHeader *m, Point3 *from, Point3 *to);
int modelGetNmShadowPoints(_modelHeader *m);
void modelGetShadowPos(_modelHeader *m, Matrix34 *mat, int index, Point3 *out, float *outF);
void P_ExtendSwoosh(int id, Point3 a, Point3 b, float width);
int P_LightningIsLive(int id);
int P_StartLightning(Point3 from, Point3 to, int width, int depth, float amp, float jitter, unsigned int color);
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width);
void P_FaceSprite(Point3 at, float size, float spin, int r, int g, int b, int a, _texture *tex, short blend, int mode);

// One step of GameObject::eRand(), on the global state.
static inline unsigned int eRandStep()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

static inline float randUnit() { return (int)eRandStep() * 0.0000152587890625f; }

// A random point in the unit sphere.
static inline Point3 sphere()
{
    Point3 r;
    float x, y, z;
    do {
        x = (float)(int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
        y = (float)(int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
        z = (float)(int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (x * x + y * y + z * z > 1.0f);
    r.z = z;
    r.y = y;
    r.x = x;
    return r;
}

static inline float lengthOf(const Point3 &a) { return sqrtf(dot(a, a)); }
static inline float distance(const Point3 &a, const Point3 &b)
{
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

// The smaller and the larger of two, by the EE's own instructions (as in gutchunk.cpp).
// FAKEMATCH: min.s and max.s through inline assembly; with a minimum and a maximum in C++ seven instructions stand in another order (0x1DC87C..0x1DC8D8, 0x1DC98C).
static inline float lower(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}
static inline float higher(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}
// The value of an attribute of an item, 0 when it does not have it.
static inline int attributeValue(item::description *d, int type)
{
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == type)
            return d->attributes[i].value;
    }
    return 0;
}

// Exact (2612 of 2612 instructions), but held back: the limits of the swoosh's width are the max.s and min.s helpers (retail 0x1DC97C..0x1DC988).
// The effects of a weapon for one frame: the swoosh behind it, the blood that flies off it, its glow, and the sparks of an electric, icy or fiery one,
// spread between the place where it was the frame before (`st`) and the one where it is now.
void fxRunWeapon(item::description *d, _modelHeader *m, fxWeaponState *st, Point3 at, short heading, _modelHeader *holder, AnimationState *anim,
                 float amount, int swinging, int hand, float scale, Matrix34 *given)
{
    Matrix34 now;
    if (levelFlags & 0x10000000)
        return;
    if (!m)
        return;
    if (swinging) {
        if (st->swingFrames < 100)
            st->swingFrames++;
    } else {
        st->swingFrames = 0;
    }
    if (swinging || attributeValue(d, 24) || attributeValue(d, 22) || attributeValue(d, 21) || *(long long *)d->pad10) {
        if (holder)
            modelGetAttachmentMatrix(holder, anim, m->weaponAttach + hand, &now, scale);
        else
            matIdent(&now);
        Matrix34 turn;
        matMakeTransYaw(&turn, at, heading + 0x4000);
        matMul(&now, &now, &turn);
    } else {
        matIdent(&now);
    }
    if (given)
        now = *given;
    if ((levelFlags & 0x100) && swinging) {
        Point3 pos(now.m[9], now.m[10], now.m[11]);
        Point3 dir(now.m[3], now.m[4], now.m[5]);
        Point3 oldPos(st->mat.m[9], st->mat.m[10], st->mat.m[11]);
        Point3 oldDir(st->mat.m[3], st->mat.m[4], st->mat.m[5]);
        Point3 from, to;
        modelGetWeaponTrailPos(m, &from, &to);
        Point3 near = pos + dir * from.y;
        Point3 far = pos + dir * to.y;
        Point3 turned = dir - oldDir;
        float speed = lengthOf(turned);
        speed *= 2.0f;
        if (speed > 1.0f)
            speed = 1.0f;
        if (speed < 0.0f)
            speed = 0.0f;
        if ((int)eRandStep() % (6 - (int)(speed * 5.0f)) == 0)
            addEffect(17, far);
    } else if (swinging && !given) {
        Point3 pos(now.m[9], now.m[10], now.m[11]);
        Point3 dir(now.m[3], now.m[4], now.m[5]);
        Point3 oldPos(st->mat.m[9], st->mat.m[10], st->mat.m[11]);
        Point3 oldDir(st->mat.m[3], st->mat.m[4], st->mat.m[5]);
        Point3 from, to;
        modelGetWeaponTrailPos(m, &from, &to);
        Point3 near = pos + dir * from.y;
        Point3 far = pos + dir * to.y;
        Point3 turned = dir - oldDir;
        float width = lower(lower(higher(lengthOf(turned) * 0.68f, 0.0f), 1.0f) * 0.3f, st->swingFrames * 0.05f);
        if (st->swoosh && st->swingFrame == frameNm - 1) {
            Point3 midPos = (pos + oldPos) * 0.5f;
            Point3 midDir = (dir + oldDir) * 0.5f;
            midDir *= 1.0f / lengthOf(midDir);
            Point3 midNear = midPos + midDir * from.y;
            Point3 midFar = midPos + midDir * to.y;
            P_ExtendSwoosh(st->swoosh, midFar, midNear, width);
        } else {
            st->swoosh = P_StartTrail(3, 1000, 0.2f, 2, 128, 128, 128, 0);
        }
        P_ExtendSwoosh(st->swoosh, far, near, width);
        if (st->blood) {
            if (g_BloodLevel > 0) {
                Point3 along = far - near;
                along *= 1.0f / lengthOf(along);
                along *= 2.0f;
                for (int i = 0; i < st->blood; i++) {
                    Point3 start = far - (far - near) * 0.7f - along * (st->blood - i);
                    Point3 step = oldPos + oldDir * to.y - far;
                    int n = i * 2;
                    step.x /= n;
                    step.y /= n;
                    step.z /= n;
                    for (int k = 0; k < n; k++) {
                        Point3 p = start + step * k;
                        Point3 vel = along * 9.0f;
                        switch (st->bloodKind) {
                        case 0:
                            break;
                        case 1:
                            P_AddParticle(&particleWeaponBlood, &p, &vel, 0.0f);
                            break;
                        case 3:
                            P_AddParticle(&particleWeaponSlime, &p, &vel, 0.0f);
                            break;
                        case 2:
                            P_AddParticle(&particleWeaponEcto, &p, &vel, 0.0f);
                            break;
                        }
                    }
                }
            }
            st->blood--;
        }
    } else {
        st->swoosh = 0;
        st->bloodKind = 0;
        st->blood = 0;
    }
    Point3 p;
    float size;
    if (*(long long *)d->pad10) {
        int points = modelGetNmShadowPoints(m);
        for (int i = 0; i < points; i++) {
            modelGetShadowPos(m, &now, i, &p, &size);
            P_FaceSprite(p, -12.856f, isin(frameNm << 10) * 250.0f + 10000.0f - 2013.0f, d->pad10[0], d->pad10[1], d->pad10[2], d->pad10[3], haloTexture2, frameNm << 6, 3);
        }
    }
    for (int i = 0; i < 2; i++) {
        short *colors[2] = {d->pad18, d->pad10};
        short *c = colors[i];
        for (int j = 0; j < 4; j++, c++) {
            if (*c > 0) {
                *c -= 2;
                if (*c < 0)
                    *c = 0;
            }
            if (*c < 0) {
                *c += 2;
                if (*c > 0)
                    *c = 0;
            }
        }
    }
    if (attributeValue(d, 24) && amount > 0.0f) {
        float age = 0.0f;
        Point3 tip(0.0f, 0.0f, 36.0f);
        matTransform(&tip, &now, &tip);
        Point3 oldTip(0.0f, 0.0f, 36.0f);
        matTransform(&oldTip, &st->mat, &oldTip);
        float way = distance(tip, oldTip);
        if (way > 30.0f)
            way = 30.0f;
        int n = (int)(((int)(way * 13.13f) + 1) * amount);
        age = way * 0.0029099997f;
        float part = 1.0f / n;
        Matrix34 step;
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 3; c++)
                step.m[r * 3 + c] = (now.m[r * 3 + c] - st->mat.m[r * 3 + c]) * part;
        Matrix34 cur = st->mat;
        float ageStep = part * 0.0416666666f;
        int points = modelGetNmShadowPoints(m);
        int count = n / 4;
        if (count < 8)
            count = 8;
        for (int i = 0; i < count; i++) {
            Point3 p;
            modelGetShadowPos(m, &cur, (int)eRandStep() % points, &p, &size);
            float s = size * 0.00001f * 35.35f;
            Point3 start(((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s);
            p += start;
            Point3 vel(0.0f, 0.0f, 19.74f);
            vel += sphere() * 3.0f;
            P_AddParticle(&lightningSwordParticle, &p, &vel, age);
            for (int r = 0; r < 4; r++)
                for (int c = 0; c < 3; c++)
                    cur.m[r * 3 + c] += step.m[r * 3 + c];
            age += ageStep;
        }
        Point3 a, b;
        modelGetShadowPos(m, &now, (int)eRandStep() % points, &a, &size);
        modelGetShadowPos(m, &now, (int)eRandStep() % points, &b, &size);
        if (!st->lightning || !P_LightningIsLive(st->lightning))
            st->lightning = P_StartLightning(a, b, 107, 4, 7.78f, 2.47f, 0x5E808080);
        else
            P_MoveLightning(st->lightning, a, b, (int)(amount * 94.0f), -1);
    } else {
        st->lightning = 0;
    }
    if (attributeValue(d, 22)) {
        float age = 0.0f;
        Point3 tip(0.0f, 0.0f, 36.0f);
        matTransform(&tip, &now, &tip);
        Point3 oldTip(0.0f, 0.0f, 36.0f);
        matTransform(&oldTip, &st->mat, &oldTip);
        float way = distance(tip, oldTip);
        if (way > 30.0f)
            way = 30.0f;
        int n = (int)(((int)(way * 13.13f) + 26) * amount);
        age = way * 0.0029099997f;
        float part = 1.0f / n;
        Matrix34 step;
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 3; c++)
                step.m[r * 3 + c] = (now.m[r * 3 + c] - st->mat.m[r * 3 + c]) * part;
        Matrix34 cur = st->mat;
        float ageStep = part * 0.0416666666f;
        int points = modelGetNmShadowPoints(m);
        for (int i = 0; i < n; i++) {
            Point3 p;
            modelGetShadowPos(m, &cur, (int)eRandStep() % points, &p, &size);
            float s = size * 0.00001f * 35.35f;
            Point3 start(((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s);
            p += start;
            Point3 vel(0.0f, 0.0f, 0.0f);
            P_AddParticle(&iceSwordParticle, &p, &vel, age);
            for (int r = 0; r < 4; r++)
                for (int c = 0; c < 3; c++)
                    cur.m[r * 3 + c] += step.m[r * 3 + c];
            age += ageStep;
        }
        if (swinging) {
            {
                Point3 pos(now.m[9], now.m[10], now.m[11]);
                Point3 dir(now.m[3], now.m[4], now.m[5]);
                Point3 oldPos(st->mat.m[9], st->mat.m[10], st->mat.m[11]);
                Point3 oldDir(st->mat.m[3], st->mat.m[4], st->mat.m[5]);
                Point3 end = pos + dir * 36.0f;
                Point3 oldEnd = oldPos + oldDir * 36.0f;
                float way = distance(end, oldEnd);
                if (way > 30.0f)
                    way = 30.0f;
                int n = (int)(way * 0.229f);
                float life = way * 0.97f;
                float part = 1.0f / n;
                Point3 posStep = (oldPos - pos) * part;
                Point3 dirStep = (oldDir - dir) * part;
                for (int i = 0; i < (int)(way * 0.229f) * 2; i++) {
                    Point3 p = pos + dir * (randUnit() * 30.0f + 6.0f);
                    Point3 vel = dir * (life * randUnit());
                    vel += sphere() * 2.83f;
                    P_AddParticle(&newIceSwordParticle1, &p, &vel, 0.0f);
                    pos += posStep;
                    dir += dirStep;
                }
            }
            {
                Point3 pos(now.m[9], now.m[10], now.m[11]);
                Point3 dir(now.m[3], now.m[4], now.m[5]);
                Point3 oldPos(st->mat.m[9], st->mat.m[10], st->mat.m[11]);
                Point3 oldDir(st->mat.m[3], st->mat.m[4], st->mat.m[5]);
                Point3 end = pos + dir * 36.0f;
                Point3 oldEnd = oldPos + oldDir * 36.0f;
                float way = distance(end, oldEnd);
                if (way > 30.0f)
                    way = 30.0f;
                int n = (int)(way * 0.229f);
                float life = way * 0.97f;
                float part = 1.0f / n;
                Point3 posStep = (oldPos - pos) * part;
                Point3 dirStep = (oldDir - dir) * part;
                for (int i = 0; i < n; i++) {
                    Point3 p = pos + dir * (randUnit() * 30.0f + 6.0f);
                    Point3 vel = dir * (life * randUnit());
                    vel += sphere() * 2.83f;
                    P_AddParticle(&newIceSwordParticle2, &p, &vel, 0.0f);
                    pos += posStep;
                    dir += dirStep;
                }
            }
        }
    }
    if (attributeValue(d, 21)) {
        float age = 0.0f;
        Point3 tip(0.0f, 0.0f, 36.0f);
        matTransform(&tip, &now, &tip);
        Point3 oldTip(0.0f, 0.0f, 36.0f);
        matTransform(&oldTip, &st->mat, &oldTip);
        float way = distance(tip, oldTip);
        if (way > 30.0f)
            way = 30.0f;
        int n = (int)(((int)(way * 13.13f) + 16) * amount);
        age = way * 0.0029099997f;
        float part = 1.0f / n;
        Matrix34 step;
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 3; c++)
                step.m[r * 3 + c] = (now.m[r * 3 + c] - st->mat.m[r * 3 + c]) * part;
        Matrix34 cur = st->mat;
        float ageStep = part * 0.0416666666f;
        int points = modelGetNmShadowPoints(m);
        for (int i = 0; i < n; i++) {
            Point3 p;
            modelGetShadowPos(m, &cur, (int)eRandStep() % points, &p, &size);
            float s = size * 0.00001f * 35.35f;
            Point3 start(((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s);
            p += start;
            Point3 vel(0.0f, 0.0f, 19.74f);
            vel += sphere() * 6.589f;
            P_AddParticle(&newFlameSwordParticle2, &p, &vel, age);
            if (!(i & 15)) {
                P_AddParticle(&newFlameSwordParticle1, &p, &vel, age);
                p.z += 6.0f;
                Point3 spread(4.0f, 4.0f, 19.74f);      // not used, but retail sets it (0x1DE924..0x1DE930)
                vel += sphere() * 3.5f;
                P_AddParticle(&newFlameSwordParticle3, &p, &vel, age);
            }
            for (int r = 0; r < 4; r++)
                for (int c = 0; c < 3; c++)
                    cur.m[r * 3 + c] += step.m[r * 3 + c];
            age += ageStep;
        }
    }
    if (swinging)
        st->swingFrame = frameNm;
    st->mat = now;
}
