// Unit main/GutChunk.
#include "creature.h"
#include "gameobject.h"
#include "attribute.h"
#include "attributeset.h"
#include "camera.h"
#include "playergold.h"

#include "particle.h"
#include "model.h"
#include "math3d.h"
#include "fx.h"
#include "rainoffirespell.h"

void fxUpdateDust(int, int, int, int, int, int, int, int);

extern int g_BloodLevel;

void objectAddToRunList(GameObject *o);

void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);

char scriptGetGameState(char *name);

extern "C" char *strcpy(char *dst, const char *src);
void ustrcpy(unsigned short *dst, unsigned short *src);

extern ParticleDef shimmerElementalParticle;
int gameCloseToCamera(Point3 *p);

void modelGetAttachmentMatrix(_modelHeader *m, AnimationState *anim, int n, Matrix34 *out, float scale);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void modelGetShadowPos(_modelHeader *m, Matrix34 *mat, int index, Point3 *out, float *outF);

_drawRecord *modelDrawEffect(_modelHeader *m, _texture *t, int a, Matrix34 *mat, float f, AnimationState *st, unsigned long flags);
void matMakeTrans(Matrix34 *m, Point3 at);
void matRot(Matrix34 *m, int axis, short angle);
void matScale(Matrix34 *m, float x, float y, float z);

extern void lightSetAmbientColor(short *color);

struct Font;
extern Font *defaultFont;
extern Matrix44 worldViewMatrix;
extern int damageDisplayOn;
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd(void);
void fontPrintCentered(int x, int y, char *text, int color);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
float matTransform(Point3 *out, Matrix44 *m, Point3 *in);

extern char *fxResourceMap[28];         // the names of the resources of the effects (the lump first)

#ifndef FAYDARK_PC
extern "C" float sqrtf(float);
#endif

void P_SetTrailColor(int id, int r, int g, int b, int a);

extern ParticleDef hitParticleDust2_007D69C0;
#include "monsters.h"
#include "insphere.h"

void objectAddToMediumRunList(GameObject *o);

void matMakeTrans(Matrix34 *m, Point3 at);
void matRot(Matrix34 *m, int axis, short angle);
void matScale(Matrix34 *m, float x, float y, float z);

void objectUpdateInGrid(GameObject *o);

void matIdent(Matrix34 *m);
void matTrans(Matrix34 *a, float x, float y, float z);

extern ParticleDef froststormParticle3;

#include "lightset.h"

extern ParticleDef flyingIcePuffParticle;
extern ParticleDef iceHitParticle;

extern ParticleDef fireParticle_007D5FC0;

extern unsigned int eRandState;

extern ParticleDef crispyCritterParticle;

extern ParticleDef fireElementalBurstParticle;

// Draft, same size, 143/158 aligned: only the allocation of the saved registers differs (retail: s2 = the copy of the direction,
// s3 = the particle velocity, s4 = &pos, s5 = the particle definition, s6 = the direction being drawn; ours rotates them), the
// stack layout (velocity at 0x10, copy at 0x20, direction at 0x30) is right.

// A flying block of ice leaves a trail of puffs for its first 90 frames; once it has hit something (up to three times) it
// throws 30 ice particles in random directions around it.
// A scaled copy of a.
static inline Point3 scaled(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

struct fxBallLightningState;

extern "C" int sprintf(char *dst, const char *fmt, ...);
void soundPlaySequence(AnimationHeader *anim, Point3 at, float volume);

extern ParticleDef vaporParticle;

extern ParticleDef splashParticle_0042AE10;
extern unsigned int eRandState;

#include "vec.h"

// The smaller and the larger of two, by the EE's own instructions (as in camera.cpp).
// FAKEMATCH: min.s and max.s through inline assembly; retail has the constants 300 and 79 as the first operands, a minimum in C++ puts them second.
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

inline float lesser(float a, float b) { return a < b ? a : b; }
inline float larger(float a, float b) { return a > b ? a : b; }
void lightAdd(Light *l);
__listNode *listOnewayLink(ListHead *a, ListHead *b, void *obj);

extern ParticleDef snowParticle2;

extern ParticleDef gasParticle;

extern ParticleDef particleBloodDrop;
extern ParticleDef particleEctoDrop;
extern ParticleDef particleSlimeDrop;
void floorAdd(Point3 pos, short heading, float size, int a, int b);

extern ParticleDef coneOfColdParticle1;
extern ParticleDef snowParticle1_007D5F70;
extern unsigned int eRandState;

extern ParticleDef BurningHandsParticle1;
extern ParticleDef LineParticle1;

extern ParticleDef cFireParticle;
extern ParticleDef cSmokeParticle;

extern ParticleDef ballSparkParticle_007D6330;
extern ParticleDef ballSmokeParticle_007D6380;
int P_StartLightning(Point3 from, Point3 to, int width, int depth, float amp, float jitter, unsigned int color);

extern ParticleDef ballParticle_007D6010;
extern ParticleDef trailParticle_007D6060;


// The functions of this unit, in the original's order below.

// A random point of the unit ball (the first one of the random cube that falls inside).
static inline Point3 randomUnitDirection(GameObject *o)
{
    Point3 dir;
    do {
        dir.x = (int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        dir.y = (int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        dir.z = (int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z > 1.0f);
    return dir;
}

// One step of GameObject::eRand(), on the global state.
static inline unsigned int eRandStep()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

// A random point in the unit sphere, by the shared generator.
inline void randomInSphere(Point3 &v)
{
    do {
        v.x = (int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
        v.y = (int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
        v.z = (int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (v.x * v.x + v.y * v.y + v.z * v.z > 1.0f);
}

inline void normalize3(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

// A random point in the unit sphere, by the shared generator, by value.
inline Point3 pointInSphere()
{
    Point3 v;
    do {
        v.x = (int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
        v.y = (int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
        v.z = (int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (v.x * v.x + v.y * v.y + v.z * v.z > 1.0f);
    return v;
}

inline float randomBetween(float lo, float hi) { return lo + (int)eRandStep() * 0.0000152587890625f * (hi - lo); }

#define ROUND(x) ((int)((x) >= 0 ? (x) + 0.5f : (x) - 0.5f))

// A random point in the unit sphere, from the global state.
static inline void inSphere(Point3 *p)
{
    do {
        p->x = (float)(int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
        p->y = (float)(int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
        p->z = (float)(int)eRandStep() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (p->x * p->x + p->y * p->y + p->z * p->z > 1.0f);
}

// A random point of the unit ball, from the global generator.
static inline Point3 randomBallPoint()
{
    Point3 dir;
    do {
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        dir.x = (int)(eRandState >> 16) * 0.0000152587890625f * 2.0f - 1.0f;
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        dir.y = (int)(eRandState >> 16) * 0.0000152587890625f * 2.0f - 1.0f;
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        dir.z = (int)(eRandState >> 16) * 0.0000152587890625f * 2.0f - 1.0f;
    } while (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z > 1.0f);
    return dir;
}

// The global generator, which retail inlines here (the members above use GameObject's own seed).
static inline unsigned int eRand()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

// A gut chunk of the effects lump: the texture depends on bit 1 of its kind.
GutChunk::GutChunk(Point3 at, int drawFlags, int kind, float scale)
    : PhProp(at, fxResourceMap[0], fxResourceMap[20], fxResourceMap[kind & 2 ? 24 : 22], drawFlags, 0xA41, 0, 1.0f)
{
    this->kind = kind;
    startPos = pos;
    splatsLeft = 2;
    settled = 0;
}

// A chunk of gore or ice from a model of the given lump: it remembers where it started.
GutChunk::GutChunk(Point3 at, char *lump, char *model, char *texture, long drawFlags, int c, int kind, float scale)
    : PhProp(at, lump, model, texture, drawFlags, c, 0, scale)
{
    this->kind = kind;
    startPos = pos;
    splatsLeft = 2;
    settled = 0;
}

// The same for a model that is shown with an animation state.
GutChunk::GutChunk(Point3 at, short h, _modelHeader *model, AnimationState *anim, char *lump, char *name, char *texture,
                   long drawFlags, int c, int kind, float scale)
    : PhProp(at, h, model, anim, lump, name, texture, drawFlags, c, 0, scale)
{
    this->kind = kind;
    startPos = pos;
    splatsLeft = 2;
    settled = 0;
}

// A gut chunk is only drawn with the blood setting on (or in a single player game), and not while its flag 1 is set.
void GutChunk::msg_draw()
{
    if ((g_BloodLevel || !netNetworkMode) && !(kind & 1))
        PhProp::msg_draw();
}

// A light of colour (r, g, b, a) and radius `radius` that moves to colour (r2, g2, b2, a2) and radius `radius2` over `seconds`
// (at least one frame), optionally following `owner`.
LightEffect::LightEffect(Point3 pos, float r, float g, float b, float a, float r2, float g2, float b2, float a2, float radius,
                         float radius2, float sortKey, float seconds, GameObject *owner, int flag)
    : GameObject(pos, 0, 0),
      light(pos, (int)r, (int)g, (int)b, (int)a, radius, sortKey)
{
    flags |= 3;
    if (owner)
        listOnewayLink(&follows, LINKS(owner), owner);
    int frames = 1;
    int wanted = (int)(seconds * 60.0f);
    if (wanted > 0)
        frames = wanted;
    endFrame = frameNm + frames;
    red = r;
    green = g;
    blue = b;
    strength = a;
    float inv = 1.0f / frames;
    redStep = (r2 - r) * inv;
    greenStep = (g2 - g) * inv;
    blueStep = (b2 - b) * inv;
    strengthStep = (a2 - a) * inv;
    reach = radius;
    reachStep = (radius2 - radius) * inv;
    objectAddToRunList(this);
    darkens = flag;
}

// The effect of a recall: a glowing cylinder where the player stands, and the effect's own timers (the order of the four
// stores is the permuter's: f50, f58, the float, f54).
RecallEffect::RecallEffect(Point3 at) : GameObject(at, 0, 0)
{
    flags |= 0x4009;
    new (blockAlloc(sizeof(GlowingCylinder))) GlowingCylinder(pos, 70, 86, 126, 250);
    f50 = 0;
    f58 = 0;
    f5C = 6.5218373f;
    f54 = 1;
}

// An invisible missile that only hurts: it flies on with `vel`; bit 4 of `dmgFlags` makes it collide too.
DummyDamager::DummyDamager(Point3 pos, Point3 vel, int a, int size, int dmgFlags, float f, int c, Creature *owner, short s)
    : Projectile(pos, owner, 0)
{
    velocity = vel;
    framesLeft = a;
    radius = (float)size;
    damagerFlags = dmgFlags;
    damage = f;
    hurtKinds = c;
    f6E = s;
    flags |= 0x4008;
    if (dmgFlags & 4)
        flags |= 1;
    objectAddToRunList(this);
}

// A water spout: its direction (18.4 units long) follows the heading it is given.
WaterSpout::WaterSpout(Point3 pos, int h) : GameObject(pos, 0, 0)
{
    c28 = -16;
    heading = h;
    jet.x = icos((short)h) * 18.4;
    jet.y = isin(heading) * 18.4;
    flags = 9;
    objectAddToRunList(this);
    listed = 0;
    drawn = 0;
}

GlowingCylinder::GlowingCylinder(Point3 pos, int a, int b, int c, int d) : GameObject(pos, 0, 0)
{
    framesLeft = a;
    flags |= 0x4009;
    red = b;
    green = c;
    blue = d;
    flags |= 0x4009;
    objectAddToRunList(this);
    c28 = 0x30;
    trail1 = P_StartTrail(1, 0xF4, 0.4f, 4, 0x56, 0x7E, 0xFA, 0xC8);
    P_ExtendTrail(trail1, this->pos);
    trail2 = P_StartTrail(1, 0xF4, 0.4f, 4, 0x56, 0x7E, 0xFA, 0xC8);
    P_ExtendTrail(trail2, this->pos);
}

// A chunk of gore tumbling about: it drips blood (ecto with bit 1, slime with bit 2) while it rises, splats a decal on the
// floor when it lands hard (and once more when it comes to rest), and squelches as it bounces.
void GutChunk::msg_run()
{
    PhProp::msg_run();
    if (body.vel.z > 1.0f) {
        if (eRand() % 3 == 0 && g_BloodLevel) {
            Point3 at = pos;
            Point3 still(0, 0, 0);
            if (kind & 4)
                P_AddParticle(&particleSlimeDrop, &at, &still, 0.0f);
            else if (kind & 2)
                P_AddParticle(&particleEctoDrop, &at, &still, 0.0f);
            else
                P_AddParticle(&particleBloodDrop, &at, &still, 0.0f);
        }
    }
    float floorZ = worldFindHeight(world, pos, 8.0f);
    Point3 where = pos;
    where.z = floorZ;
    if ((kind & 1) && !(kind & 8) && where.z < pos.z && where.z > -10000.0f && ((lastVelZ > -1.0f && body.vel.z < -1.0f) || (lastVelZ > -2.0f && body.vel.z < -2.0f))) {
        if (kind & 4)
            floorAdd(where, eRand(), 12.0f, (eRand() & 1) + 4, 0);
        else if (kind & 2)
            floorAdd(where, eRand(), 12.0f, (eRand() & 1) + 7, 0);
        else
            floorAdd(where, eRand(), 12.0f, (eRand() & 1) + 1, 0);
    }
    if (lastVelZ < 0.0f && body.vel.z > 0.0f) {
        if (lastVelZ < -1.0f)
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "bf_water.anm"), this, 0.5f);
        if (kind & 1) {
            delete this;
            return;
        }
        if (splatsLeft) {
            if (!(kind & 8) && where.z < pos.z && where.z > -10000.0f) {
                if (kind & 4)
                    floorAdd(where, eRand(), 12.0f, eRand() % 1 + 4, 0);
                else if (kind & 2)
                    floorAdd(where, eRand(), 12.0f, eRand() % 1 + 7, 0);
                else
                    floorAdd(where, eRand(), 12.0f, eRand() % 1 + 1, 0);
            }
            splatsLeft--;
        }
    }
    if (!(kind & 1) && !settled && body.vel.x < 0.1f && body.vel.y < 0.1f) {
        settled = 1;
        if (!(kind & 8) && where.z <= pos.z && where.z > -10000.0f) {
            if (kind & 4)
                floorAdd(where, eRand(), 12.0f, 3, 1);
            else if (kind & 2)
                floorAdd(where, eRand(), 12.0f, 6, 1);
            else
                floorAdd(where, eRand(), 12.0f, 0, 1);
        }
    }
    lastVelZ = body.vel.z;
}

inline void setLightColor(Light &l, short r, short g, short b, short a)
{
    l.worldCol[0] = l.colR = r;
    l.worldCol[1] = l.colG = g;
    l.worldCol[2] = l.colB = b;
    l.worldCol[3] = l.colA = a;
}

inline void setLightRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// Exact, but held back: the limits are the max.s and min.s helpers (retail 0x1d460c..0x1d4648).
// A light that changes its colour (red..strength plus the steps redStep..strengthStep) and size (reach plus reachStep) every frame, sits above its owner
// and goes out at frame endFrame. With darkens set the colours may go negative (the light then darkens).
void LightEffect::msg_run()
{
    red += redStep;
    green += greenStep;
    blue += blueStep;
    strength += strengthStep;
    reach += reachStep;
    if (darkens) {
        red = maxF(red, -255.0f);
        red = minF(red, 255.0f);
        green = maxF(green, -255.0f);
        green = minF(green, 255.0f);
        blue = maxF(blue, -255.0f);
        blue = minF(blue, 255.0f);
    } else {
        red = maxF(red, 0.0f);
        red = minF(red, 255.0f);
        green = maxF(green, 0.0f);
        green = minF(green, 255.0f);
        blue = maxF(blue, 0.0f);
        blue = minF(blue, 255.0f);
    }
    light.worldCol[0] = light.colR = (int)red;
    light.worldCol[1] = light.colG = (int)green;
    light.worldCol[2] = light.colB = (int)blue;
    light.worldCol[3] = light.colA = (int)strength;
    setLightRadius(&light, reach);
    GameObject *owner = 0;
    if (follows.first)
        owner = (GameObject *)follows.first->object;
    if (owner)
        *(Point3 *)&light.x = owner->pos + Point3(0, 0, 36.0f);
    if (!(frameNm < endFrame))
        delete this;
}

// Draft, 158/279 aligned, 0x450 vs 0x464: retail walks p, v and pos through pointer copies (s3..s5, three more saved registers,
// frame 224 vs ours 208) and orders the two locals dir (0x30) / at (0x20) the other way; the unused normalised `dir` is kept
// because retail computes it. Constants: 12.129 = D_004806E0, 0.05 = D_004806E4.
// Flies on for framesLeft frames; when it hits something (bit 3: a StaticFire with the sprite's strength, bit 4: a burst of 128 snow
// particles thrown back off the surface) it goes out (bit 1) or when its time or its flight is over (bit 0).
void DummyDamager::msg_run()
{
    if (--framesLeft <= 0) {
        delete this;
        return;
    }
    int hit = move(velocity);
    if (!hit)
        return;
    if (hit == 1) {
            if (damagerFlags & 8) {
                Point3 at;
                Point3 dir(velocity.x, velocity.y, velocity.z);
                float inv = 1.0f / sqrtf(dot(dir, dir));
                dir *= inv;
                at.x = pos.x;
                at.y = pos.y;
                at.z = pos.z;
                float life = ((int)eRand() * 0.0000152587890625f * 6.0f + 2.0f) * 60.0f;
                new (blockAlloc(sizeof(StaticFire))) StaticFire(at, life, (int)life, 0.5f);
            }
            if (damagerFlags & 0x10) {
                for (int i = 0; i < 128; i++) {
                    Point3 p, v;
                    inSphere(this, &p);
                    p *= 10.0f;
                    p += pos;
                    inSphere(this, &v);
                    v *= 12.129f;
                    v.z += 10.0f;
                    v.x -= velocity.x * 0.05f;
                    v.y -= velocity.y * 0.05f;
                    v.z -= velocity.z * 0.05f;
                    P_AddParticle(&snowParticle2, &p, &v, 0.0f);
                }
            }
        if (damagerFlags & 2) {
            delete this;
            return;
        }
    }
    if (damagerFlags & 1)
        delete this;
}

// What the damager does to what it touches: a creature is hit only if it is an enemy of the damager's owner; the damage
// is gameAttackResolver's, with an item description that carries the effect asked for in damagerFlags (bit 4: attribute 0x16, bit 3:
// 0x15, worth `damage` and used up once).
void DummyDamager::msg_collision(GameObject *other)
{
    if (other->flags & 0x40)
        return;
    if (other->flags & 0x20) {
        if (!((Creature *)other)->isEnemy((GameObject *)this->owner.first->object))
            return;
    }
    item::description desc;
    if (damagerFlags & 0x10) {
        setAttribute(&desc, 0x16, (int)damage, (int)damage, 0);
        damage = 0;
    } else if (damagerFlags & 8) {
        setAttribute(&desc, 0x15, (int)damage, (int)damage, 0);
        damage = 0;
    }
    GameObject *owner = 0;
    if (this->owner.first)
        owner = (GameObject *)this->owner.first->object;
    gameAttackResolver(other, owner, damage, damage, 1000000, 0, 0, hurtKinds, &desc, false);
}

extern ParticleDef hitParticleBlood;
extern ParticleDef hitParticleBigBlood;
// What a hit throws up at `pos`: `kind` 0, 1 and 9 blood (with a sound), 2 dust, 3 and 6 slime, 4 jelly, 5 fires, 7 dirt, 8
// snow, 10 ice, 11 and 12 onyx, 13 to 15 a mote of magic, 16 the stars of a stun, 18 those of confusion, 17 a bubble.
void addEffect(int kind, Point3 pos)
{
    if (kind != 5 && !gameCloseToCamera(&pos))
        return;
    static ParticleDef hitParticleEcto(100, 90, 15, 204, 80, 70, 5, 0, 4.5f, 1.2f, -2.65f, 1, 0, 6, 0);
    static ParticleDef hitParticleDust(92, 89, 64, 34, 92, 85, 64, 0, 20.68f, 9.55f, -5.03f, 2, 0, 2, 0);
    static ParticleDef hitParticleSlime(39, 108, 40, 53, 40, 87, 19, 0, 3.98f, 16.48f, -5.49f, 3, 0, 2, 0);
    static ParticleDef hitParticleJelly(39, 40, 108, 53, 160, 160, 220, 0, 3.98f, 16.48f, -5.49f, 3, 0, 2, 0);
    static ParticleDef dirtParticle1(22, 21, 6, 235, 20, 19, 6, 0, 42.9284451f, 56.3326615f, -1.20938f, 2, 0, 4, 0);
    static ParticleDef hitParticleSnowHit(108, 115, 130, 34, 108, 115, 130, 0, 20.68f, 9.55f, -5.03f, 2, 0, 2, 0);
    static ParticleDef hitParticleIceHit(100, 210, 238, 90, 4, 63, 105, 0, 20.68f, 30.55f, 2.03f, 2, 0, 2, 0);
    static ParticleDef hitParticleIce1(100, 210, 238, 90, 4, 63, 105, 0, 5.62f, 5.75f, -5.0f, 3, 1, 4, 0);
    static ParticleDef onyxHitParticle1(23, 23, 23, 90, 4, 13, 8, 0, 20.68f, 30.55f, 2.03f, 2, 0, 2, 0);
    static ParticleDef onyxHitParticle2(10, 10, 10, 90, 10, 10, 10, 0, 5.62f, 5.75f, -5.0f, 1, 0, 4, 0);
    static ParticleDef onyxSparkParticle(255, 255, 255, 255, 0, 0, 0, 0, 26.0f, 10.0f, -15.0f, 2, 1, 0, 0);
    static ParticleDef magicBlueParticle(80, 80, 250, 155, 50, 50, 250, 0, 1.0f, 30.0f, 0.0f, 2, 0, 9, 0);
    static ParticleDef magicGreenParticle(50, 250, 50, 105, 50, 250, 50, 0, 1.0f, 30.0f, 0.0f, 2, 0, 9, 0);
    static ParticleDef magicRedParticle(250, 20, 40, 185, 250, 20, 40, 0, 1.0f, 20.0f, 0.0f, 2, 0, 9, 0);
    static ParticleDef stunParticle(255, 255, 255, 255, 0, 0, 0, 0, 1.0f, 20.0f, 0.0f, 1, 0, 9, 0);
    static ParticleDef confuseParticle(128, 128, 0, 255, 0, 0, 0, 0, 1.0f, 40.0f, 2.0f, 2, 0, 9, 0);
    static ParticleDef bubbleParticle(180, 180, 180, 190, 120, 120, 120, 15, 0.5f, 24.0f, 5.0f, 2, 1, 16, 0);
    Point3 at;
    switch (kind) {
    case 0:
    case 1:
        if (!g_BloodLevel)
            break;
    case 9: {
            at.x = pos.x - 6.0f + (int)(eRandStep() % 12);
            at.y = pos.y - 6.0f + (int)(eRandStep() % 12);
            at.z = pos.z - 6.0f + (int)(eRandStep() % 12);
            Point3 v;
            Point3 p;
            Point3 dir;
            randomInSphere(dir);
            v.z = 0;
            normalize3(dir);
            dir *= 34.0f;
            dir.z += 4.0f;
            char name[0x40];
            sprintf(name, "dism_blood_goosh%d.anm", (eRandStep() & 3) + 1);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), pos, 1.0f);
            for (int i = 0; i < 300; i++) {
                randomInSphere(v);
                v.x *= 7.86f;
                v.y *= 7.86f;
                v.z *= 7.86f;
                float far = (int)eRandStep() * 0.0000152587890625f;
                Point3 push;
                scaleTo(&push, &dir, far);
                v += push;
                randomInSphere(p);
                p *= 0.7f;
                p.x = at.x;
                p.y = at.y;
                p.z = at.z;
                if (kind == 0)
                    P_AddParticle(&hitParticleBlood, &p, &v, 0.0f);
                else if (kind == 1)
                    P_AddParticle(&hitParticleBigBlood, &p, &v, 0.0f);
                else
                    P_AddParticle(&hitParticleEcto, &p, &v, 0.0f);
            }
            break;
        }
    case 2: {
            at.x = pos.x - 12.0f + (int)(eRandStep() % 24);
            at.y = pos.y - 12.0f + (int)(eRandStep() % 24);
            at.z = pos.z - 18.0f + (int)(eRandStep() % 36);
            for (int i = 0; i < 150; i++) {
                Point3 v, p;
                randomInSphere(v);
                v.x *= 10.45f;
                v.y *= 10.45f;
                v.z *= 10.45f;
                p.x = (int)(eRandStep() % 12) - 6 + at.x;
                p.y = (int)(eRandStep() % 12) - 6 + at.y;
                p.z = (int)(eRandStep() % 12) - 6 + at.z;
                P_AddParticle(&fxDust, &p, &v, 0.0f);
            }
            break;
        }
    case 3:
    case 6: {
            at.x = pos.x - 6.0f + (int)(eRandStep() % 12);
            at.y = pos.y - 6.0f + (int)(eRandStep() % 12);
            at.z = pos.z - 6.0f + (int)(eRandStep() % 12) + 18.0f;
            for (int i = 0; i < 150; i++) {
                Point3 v, p;
                randomInSphere(v);
                if (kind == 6) {
                    v.x *= 16.0f;
                    v.y *= 16.0f;
                    v.z *= 16.0f;
                } else {
                    v.x *= 10.16f;
                    v.y *= 10.16f;
                    v.z *= 10.16f;
                }
                p.x = at.x;
                p.y = at.y;
                p.z = at.z;
                P_AddParticle(&hitParticleSlime, &p, &v, 0.0f);
            }
            break;
        }
    case 4: {
            at.x = pos.x - 6.0f + (int)(eRandStep() % 12);
            at.y = pos.y - 6.0f + (int)(eRandStep() % 12);
            at.z = pos.z - 6.0f + (int)(eRandStep() % 12) + 18.0f;
            for (int i = 0; i < 150; i++) {
                Point3 v, p;
                randomInSphere(v);
                v.x *= 16.0f;
                v.y *= 16.0f;
                v.z *= 16.0f;
                p.x = (int)(eRandStep() % 24) - 12 + at.x;
                p.y = (int)(eRandStep() % 24) - 12 + at.y;
                p.z = (int)(eRandStep() % 24) - 12 + at.z;
                P_AddParticle(&hitParticleJelly, &p, &v, 0.0f);
            }
            break;
        }
    case 5: {
            int n = (syncRand() & 1) + 3;
            for (int i = 0; i < n; i++) {
                at.x = pos.x - 6.0f + (int)((unsigned)syncRand() % 12);
                at.y = pos.y - 6.0f + (int)((unsigned)syncRand() % 12);
                at.z = pos.z + (int)((unsigned)syncRand() % 18);
                new (blockAlloc(sizeof(Fire))) Fire(at);
            }
            break;
        }
    case 7: {
            for (int i = 0; i < 3; i++) {
                Point3 v;
                randomInSphere(at);
                at *= 15.75f;
                at.z = at.z * 0.75f + 0.07f;
                randomInSphere(v);
                v *= 4.75f;
                v.z = v.z * 0.77f + 6.05f;
                at += pos;
                P_AddParticle(&dirtParticle1, &at, &v, 0.0f);
            }
            break;
        }
    case 8: {
            at.x = pos.x - 12.0f + (int)(eRandStep() % 24);
            at.y = pos.y - 12.0f + (int)(eRandStep() % 24);
            at.z = pos.z - 18.0f + (int)(eRandStep() % 36);
            for (int i = 0; i < 300; i++) {
                Point3 v, p;
                randomInSphere(v);
                v.x *= 10.45f;
                v.y *= 10.45f;
                v.z *= 10.45f;
                p.x = (int)(eRandStep() % 24) - 12 + at.x;
                p.y = (int)(eRandStep() % 24) - 12 + at.y;
                p.z = (int)(eRandStep() % 24) - 12 + at.z;
                P_AddParticle(&hitParticleSnowHit, &p, &v, 0.0f);
            }
            break;
        }
    case 10: {
            Point3 v, p;
            at.x = pos.x - 5.0f + (int)(eRandStep() % 10);
            at.y = pos.y - 5.0f + (int)(eRandStep() % 10);
            at.z = pos.z - 5.0f + (int)(eRandStep() % 10);
            for (int i = 0; i < 25; i++) {
                randomInSphere(v);
                v.x *= 5.45f;
                v.y *= 5.45f;
                v.z *= 5.45f;
                p.x = (int)(eRandStep() % 24) - 12 + at.x;
                p.y = (int)(eRandStep() % 24) - 12 + at.y;
                p.z = (int)(eRandStep() % 24) - 12 + at.z;
                P_AddParticle(&hitParticleIceHit, &p, &v, 0.0f);
            }
            at.x = pos.x - 6.0f + (int)(eRandStep() % 12);
            at.y = pos.y - 6.0f + (int)(eRandStep() % 12);
            at.z = pos.z - 6.0f + (int)(eRandStep() % 12) + 18.0f;
            for (int i = 0; i < 80; i++) {
                randomInSphere(v);
                v.x *= 20.0f;
                v.y *= 20.0f;
                v.z *= 20.0f;
                p.x = (int)(eRandStep() % 24) - 12 + at.x;
                p.y = (int)(eRandStep() % 24) - 12 + at.y;
                p.z = (int)(eRandStep() % 24) - 12 + at.z;
                P_AddParticle(&hitParticleIce1, &p, &v, 0.0f);
            }
            break;
        }
    case 11:
    case 12: {
            Point3 v, p;
            at.x = pos.x - 5.0f + (int)(eRandStep() % 10);
            at.y = pos.y - 5.0f + (int)(eRandStep() % 10);
            at.z = pos.z - 5.0f + (int)(eRandStep() % 10);
            for (int i = 0; i < 15; i++) {
                randomInSphere(v);
                v.x *= 5.45f;
                v.y *= 5.45f;
                v.z *= 5.45f;
                p.x = (int)(eRandStep() % 24) - 12 + at.x;
                p.y = (int)(eRandStep() % 24) - 12 + at.y;
                p.z = (int)(eRandStep() % 24) - 12 + at.z;
                P_AddParticle(&onyxHitParticle1, &p, &v, 0.0f);
            }
            at.x = pos.x - 6.0f + (int)(eRandStep() % 12);
            at.y = pos.y - 6.0f + (int)(eRandStep() % 12);
            at.z = pos.z - 6.0f + (int)(eRandStep() % 12) + 18.0f;
            for (int i = 0; i < 20; i++) {
                randomInSphere(v);
                v *= 40.0f;
                p.x = (int)(eRandStep() % 24) - 12 + at.x;
                p.y = (int)(eRandStep() % 24) - 12 + at.y;
                p.z = (int)(eRandStep() % 24) - 12 + at.z;
                P_AddParticle(&onyxHitParticle2, &p, &v, 0.0f);
            }
            if (kind == 11) {
                for (int i = 0; i < 5; i++) {
                    Point3 p = pointInSphere();
                    p *= 5.0f;
                    p += at;
                    Point3 v = pointInSphere();
                    v *= 21.6f;
                    v.z += 1.633f;
                    P_AddParticle(&onyxSparkParticle, &p, &v, 0.0f);
                }
            }
            break;
        }
    case 13:
    case 14:
    case 15: {
            at = pos;
            Point3 still(0, 0, 0);
            short angle = eRandStep();
            float far = (int)eRandStep() * 0.0000152587890625f;
            at.x += icos(angle) * far * 15.0f;
            at.y += isin(angle) * far * 15.0f;
            at.z += randomBetween(-0.5f, 0.5f) * 15.0f;
            if (kind == 13)
                P_AddParticle(&magicBlueParticle, &at, &still, 0.0f);
            if (kind == 14)
                P_AddParticle(&magicGreenParticle, &at, &still, 0.0f);
            if (kind == 15)
                P_AddParticle(&magicRedParticle, &at, &still, 0.0f);
            break;
        }
    case 16: {
            at = pos;
            Point3 still(0, 0, 0);
            short angle = eRandStep();
            float far = (int)eRandStep() * 0.0000152587890625f;
            at.x += icos(angle) * far * 15.0f;
            at.y += isin(angle) * far * 15.0f;
            at.z += randomBetween(-0.5f, 0.5f) * 15.0f;
            P_AddParticle(&stunParticle, &at, &still, 0.0f);
            break;
        }
    case 18: {
            at = pos;
            Point3 still(0, 0, 0);
            short angle = eRandStep();
            float far = (int)eRandStep() * 0.0000152587890625f;
            at.x += icos(angle) * far * 15.0f;
            at.y += isin(angle) * far * 15.0f;
            at.z += randomBetween(-0.5f, 0.5f) * 15.0f;
            P_AddParticle(&confuseParticle, &at, &still, 0.0f);
            break;
        }
    case 17: {
            Point3 still(0, 0, 0);
            P_AddParticle(&bubbleParticle, &pos, &still, 0.0f);
            break;
        }
    }
}

// A flame: deletable, drawn and run every frame, with its life time of 100 frames.
Fire::Fire(Point3 pos) : GameObject(pos, 0, 0)
{
    c28 = -16;
    flags |= 0x4001;
    objectAddToRunList(this);
    framesLeft = 100;
}

// A floating text, given as an ASCII string or as wide characters, with a random drift; it shows for 3 seconds (30 frames of
// fading, or 180 when f8C is 1).
FlyingText::FlyingText(Point3 pos, char *str, int a, int b, int c, int d, unsigned short *wstr) : GameObject(pos, 0, 0)
{
    flags |= 0x4009;
    this->wide = 0;
    if (str)
        strcpy((char *)text, str);
    else
        wide = 1;
    if (wstr)
        ustrcpy(wtext, wstr);
    f84 = a;
    hidden = b;
    f80 = c;
    f8C = d;
    offsetX = eRand() % 60 - 30;
    offsetY = eRand() % 60 - 30;
    c28 = -16;
    objectAddToRunList(this);
    if (f8C == 1)
        this->framesLeft = 180;
    else
        framesLeft = 30;
    alpha = 128;
}

// Fades the text out over its last frames and removes it when they are used up.
void FlyingText::msg_run()
{
    if (framesLeft < 31)
        alpha -= 3;
    if (alpha < 0)
        alpha = 0;
    if (--framesLeft <= 0)
        delete this;
}

// A trap that shoots missiles: its tag holds the two numbers "a,b" (found with the permuter: `flags |= 9` goes last).
MissileTrap::MissileTrap(Point3 pos, int heading, char **tagList) : GameObject(pos, 0, tagList)
{
    int a = 0;
    int b = 0;
    if (tags[0])
        sscanf(tags[0], "%d,%d", &a, &b);
    this->heading = heading;
    kind = a;
    period = b;
    flags |= 9;
}

// Exact, but held back: both branches of a test do the same. Retail works out `(short)heading` and the constant 1 (0x1e5d10..0x1e5d1c)
// and uses neither, and stores the parsed number to `period` (0x1e5d20) right before the 100 (0x1e5d2c).
// A shooter: the number in its tag is read, then its timer is set to 100 frames.
Shooter::Shooter(Point3 pos, int heading, char **tagList) : GameObject(pos, 0, tagList)
{
    int value = 0;
    if (tags[0])
        sscanf(tags[0], "%d", &value);
    this->period = value;
    kind = heading;
    if ((short)heading == 1)
        period = 100;
    else
        period = 100;
    for (int i = 3; i >= 0; i--)
        arrowsLeft[i] = 0;
    playerNear = 0;
    flags |= 9;
    objectAddToMediumRunList(this);
}

FxCreatureState::~FxCreatureState()
{
}

// An ice chunk that is not drawn until its count has been used up once.
IceChunk::IceChunk(Point3 pos, int heading) : GameObject(pos, 0, 0)
{
    framesLeft = 1;
    this->heading = heading;
    flags = 9;
    objectAddToRunList(this);
}

// An ice chunk with nothing left of its count is removed the next time it is drawn.
void IceChunk::msg_draw()
{
    if (framesLeft == 0)
        delete this;
}

LooseIceChunk::LooseIceChunk(Point3 pos, int drawFlags)
    : PhProp(pos, "fx.lmp", "icechunk.vif", "icechunk.tex", drawFlags, 0x30A, 0, 1.0f)
{
}

FrostStormIceChunk::FrostStormIceChunk(Point3 pos, int drawFlags)
    : PhProp(pos, "fx.lmp", "iceshard.vif", "iceshard.tex", drawFlags, 0x302, 0, 1.0f)
{
}

// Turns a creature into dust: a dust effect at each of the points of its model's shadow.
void fxCreatureToDust(_modelHeader *model, AnimationState *anim, Point3 at, short heading, float scale, float unused)
{
    int count = modelGetNmShadowPoints(model);
    for (int i = 0; i < count; i++) {
        Point3 p;
        float f;
        modelGetShadowPos(model, anim, at, heading, i, &p, &f, 0, scale);
        addEffect(2, p);
    }
}

// Turns a weapon into sparkles: an effect at each point of the weapon's shadow, in the space of its attachment point on the
// holder.
void fxWeaponToSparkles(_modelHeader *holder, _modelHeader *weapon, AnimationState *anim, Point3 at, short heading, float scale,
                        float unused, int attach)
{
    Matrix34 mat;
    Matrix34 turn;
    modelGetAttachmentMatrix(holder, anim, weapon->weaponAttach + attach, &mat, scale);
    matMakeTransYaw(&turn, at, heading + 0x4000);
    matMul(&mat, &mat, &turn);
    int count = modelGetNmShadowPoints(weapon);
    for (int i = 0; i < count; i++) {
        Point3 p;
        float f;
        modelGetShadowPos(weapon, &mat, i, &p, &f);
        addEffect(14, p);
    }
}

inline PhIce::PhIce(Point3 pos, char *lump, char *model, char *texture, long drawFlags, int c)
    : PhProp(pos, lump, model, texture, drawFlags, c, 0, 1.0f)
{
    hits = 0;
    age = 0;
}

// A block of ice: not created at all once the ice sheet of the level has been broken.
Ice::Ice(Point3 pos, short h, char *lump, char *model, char *texture, char *a, char *b) : GameObject(pos, 0, 0)
{
    c28 = 0x78;
    if (scriptGetGameState("iceSheetBroken")) {
        delete this;
        return;
    }
    heading = h;
    flags |= 9;
    textureName = texture;
    f58 = a;
    f5C = b;
    lumpName = lump;
    modelName = model;
    this->model = (_modelHeader *)lumpFindResource(lump, model);
    this->texture = (_texture *)lumpFindResource(lumpName, textureName);
    radius = 200.0f;
    height = 200.0f;
    objectAddToRunList(this);
}

// Draws the block of ice with its model and texture, turned a quarter around its heading.
void Ice::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading + 0x4000);
    modelDraw(model, texture, 1, pos, &mat, 0, -1, 0, 0);
}

void fxClear()
{
    fxUpdateDust(92, 90, 64, 34, 92, 85, 64, 0);
}

// Sets the colours and fading of the dust particle that the fire and ice effects throw (8 colour values).
void fxUpdateDust(int r0, int g0, int b0, int a0, int r1, int g1, int b1, int a1)
{
    P_UpdateParticleType(&fxDust, r0, g0, b0, a0, r1, g1, b1, a1, 20.6f, 9.5f, -5.0f, 2, 0, 2, 0);
}

// A flame that goes out 120 frames from now; when `owner` is given it is linked to it.
LooseFire::LooseFire(Point3 pos, GameObject *owner) : GameObject(pos, 0, 0)
{
    if (owner)
        listOnewayLink(&this->owner, LINKS(owner), owner);
    endFrame = frameNm + 120;
    addEffect(5, this->pos);
    objectAddToRunList(this);
    flags |= 0x420C;
    radius = 10.0f;
}

// A loose flame burns until the frame stored when it was lit.
void LooseFire::msg_run()
{
    if (endFrame < frameNm)
        delete this;
}

// A flame that burns for `seconds` (without a limit when it is 0), with a random flicker phase and speed.
FireEffect::FireEffect(Point3 pos, float seconds) : GameObject(pos, 0, 0)
{
    flags |= 0x420C;
    framesLeft = 0;
    if (seconds > 0)
        framesLeft = (int)(seconds * 60.0f);
    picture = eRand() % 60;
    size = eRand() % 6000 + 8000;
    objectAddToRunList(this);
}

// Counts the frames of its flicker and the life time that is left; the object deletes itself when that runs out.
void FireEffect::msg_run()
{
    if (++picture >= 60)
        picture = 0;
    if (framesLeft) {
        if (--framesLeft == 0)
            delete this;
    }
}

// A cloud of poison gas: it works `delay` frames from now, `a` is its strength (at least 10), linked to its owner if it has one.
poisonGasSpell::poisonGasSpell(Point3 pos, int delay, int a, int b, GameObject *owner, int c) : GameObject(pos, 0, 0)
{
    startPos = pos;
    endFrame = frameNm + delay;
    strength = a;
    f68 = b;
    poison = c;
    if (owner)
        listOnewayLink(&this->owner, LINKS(owner), owner);
    if (strength < 10)
        strength = 10;
    flags |= 3;
    cloudRadius = 10.0f;
    objectAddToRunList(this);
}

// A cloud of dust: it lives from now for `delay` frames, with a puff rate of at least 10.
dustCloud::dustCloud(Point3 pos, int delay, int rate, int a, int b) : GameObject(pos, 0, 0)
{
    startPos = pos;
    endFrame = frameNm + delay;
    hurtsCyclops = a;
    damage = b;
    strength = rate;
    if (strength < 10)
        strength = 10;
    flags |= 3;
    cloudRadius = 10.0f;
    objectAddToRunList(this);
}

// A shaft of light that lives for `life` frames.
GlowingShaft::GlowingShaft(Point3 pos, int life, int a, int b, int c) : GameObject(pos, 0, 0)
{
    framesLeft = life;
    this->life = life;
    red = a;
    green = b;
    blue = c;
    flags |= 0x4009;
    objectAddToRunList(this);
    c28 = 0x30;
}

// The shaft's life time counts down; at 0 it removes itself.
void GlowingShaft::msg_run()
{
    if (--framesLeft <= 0)
        delete this;
}

FrostStormIceShard::FrostStormIceShard(Point3 at, Point3 vel, float scale) : GameObject(at, 0, 0)
{
    flags |= 0x421D;
    pos = at;
    landed = 0;
    expireFrame = frameNm + 120;
    this->vel = vel;
    radius = scale * 12.0f;
    this->scale = scale;
    objectUpdateInGrid(this);
    objectAddToRunList(this);
}

// Burning hands: three fans of fire particles that wobble around `angle`, a line of sparks straight ahead, and every 8th
// frame an invisible damager.
void burningHands(Point3 pos, int angle, Creature *owner)
{
    int spread = 1890;
    int first = angle - spread;
    Point3 dir;
    Point3 at;
    Point3 vel;
    for (int i = 0; i < 3; i++) {
        dir.x = icos((int)(first + i * spread + isin(i * 20244 + (frameNm << 11)) * 678.0f)) * 61.32f;
        dir.y = isin((int)(first + i * spread + icos(i * 20244 + (frameNm << 11)) * 678.0f)) * 61.32f;
        for (int j = 0; j < 5; j++) {
            randomInSphere(at);
            at *= 1.12f;
            at += pos;
            randomInSphere(vel);
            vel *= 2.655f;
            vel.x += dir.x;
            vel.y += dir.y;
            P_AddParticle(&BurningHandsParticle1, &at, &vel, 0.0f);
        }
    }
    dir.x = icos(angle) * 61.32f;
    dir.y = isin(angle) * 61.32f;
    for (int j = 0; j < 5; j++) {
        randomInSphere(at);
        at *= 1.12f;
        at += pos;
        randomInSphere(vel);
        vel *= 20.689f;
        vel.x += dir.x;
        vel.y += dir.y;
        P_AddParticle(&LineParticle1, &at, &vel, 0.0f);
    }
    Point3 push;
    scaleTo(&push, &vel, 4.0f);
    if (!(frameNm & 7)) {
        short s = 1;
        new (blockAlloc(sizeof(DummyDamager))) DummyDamager(at, push, 30, 4, 10, 1.067f, 0x80C040, owner, s);
    }
}

// Exact, but held back: the damager's last argument through a `short` of its own. In retail (0x1d8b5c, 0x1d8b9c) the 1 is loaded only
// after the 30 is stored, into the same register; the constant in the call itself is loaded with the others, into a register of its own.
// Cone of cold: sprays frost and snow particles along `angle`, and every 8th frame throws out an invisible damager.
void coneOfCold(Point3 pos, int angle, Creature *owner)
{
    Point3 dir;
    Point3 at;
    Point3 vel;
    dir.x = icos(angle) * 61.32f;
    dir.y = isin(angle) * 61.32f;
    for (int i = 0; i < 16; i++) {
        randomInSphere(at);
        at *= 1.12f;
        at += pos;
        randomInSphere(vel);
        vel *= 12.129f;
        vel.x += dir.x;
        vel.y += dir.y;
        P_AddParticle(&coneOfColdParticle1, &at, &vel, 0.0f);
    }
    for (int i = 0; i < 32; i++) {
        randomInSphere(at);
        at *= 10.0f;
        at += pos;
        randomInSphere(vel);
        vel *= 12.129f;
        vel.x += dir.x * 0.5f;
        vel.y += dir.y * 0.5f;
        P_AddParticle(&snowParticle1_007D5F70, &at, &vel, 0.0f);
    }
    Point3 push;
    scaleTo(&push, &vel, 4.0f);
    if (!(frameNm & 7)) {
        short s = 1;
        new (blockAlloc(sizeof(DummyDamager))) DummyDamager(at, push, 30, 4, 18, 5.0f, 0x80C040, owner, s);
    }
}

// Three copies of the cylinder model, the first two turning one way and back and the third faster, with an ambient light
// of the cylinder's colour that fades in over its first frames and out over its last ones.
void GlowingCylinder::msg_draw()
{
    short color[4];
    float fade = 1.0f;
    int n = framesLeft;
    if (n >= 61) {
        fade = (70.0f - n) * 0.1f;
        color[0] = (int)(red * fade);
        color[1] = (int)(green * fade);
        color[2] = (int)(blue * fade);
    } else if (n < 10) {
        fade = n * 0.1f;
        color[0] = (int)(red * fade);
        color[1] = (int)(green * fade);
        color[2] = (int)(blue * fade);
    } else {
        color[0] = red;
        color[1] = green;
        color[2] = blue;
    }
    color[3] = 0;
    lightSetAmbientColor(color);
    Matrix34 mat;
    matMakeTrans(&mat, pos);
    matRot(&mat, 2, frameNm * 128);
    matScale(&mat, 0.8f, 0.8f, fade + 1.0f);
    _modelHeader *model = (_modelHeader *)lumpFindResource("fx.lmp", "cylinder.vif");
    _texture *tex = (_texture *)lumpFindResource("fx.lmp", "cylinder.tex");
    modelDrawEffect(model, tex, 3, &mat, 2000.0f, 0, -1);
    matMakeTrans(&mat, pos);
    matRot(&mat, 2, -frameNm * 145);
    matScale(&mat, 1.0f, 1.0f, fade + 1.0f);
    modelDrawEffect(model, tex, 3, &mat, 2000.0f, 0, -1);
    matMakeTrans(&mat, pos);
    matRot(&mat, 2, frameNm * 630 / 4);
    matScale(&mat, 1.2f, 1.2f, fade + 1.0f);
    modelDrawEffect(model, tex, 3, &mat, 2000.0f, 0, -1);
    lightResetOptionalParams();
}

// The two trails of the cylinder circle around its centre (20 units out, turning with the frame number) while it rises; for
// its last 35 frames their colours fade out, and when its count runs out it removes itself.
void GlowingCylinder::msg_run()
{
    Point3 p;
    p.x = pos.x + icos(frameNm << 11) * 20.0f;
    p.y = pos.y + isin(frameNm << 11) * 20.0f;
    p.z = pos.z + (float)((70 - framesLeft) * 2);
    P_ExtendTrail(trail1, p);
    p.x = pos.x - icos(frameNm << 11) * 20.0f;
    p.y = pos.y - isin(frameNm << 11) * 20.0f;
    P_ExtendTrail(trail2, p);
    if (framesLeft < 35) {
        float t = framesLeft * 0.028571428f;     // 1/35
        int r, g, b, a;
        r = (int)(t * 86.0f);
        g = (int)(t * 126.0f);
        b = (int)(t * 250.0f);
        a = (int)(t * 200.0f);
        P_SetTrailColor(trail1, r, g, b, a);
        P_SetTrailColor(trail2, r, g, b, a);
    }
    if (--framesLeft <= 0)
        delete this;
}

void Fire::msg_run()
{
    Point3 vel, at;
    int alpha = 60;
    if (framesLeft < 20)
        alpha = 60 - (20 - framesLeft) * 3;
    else if (framesLeft > 80)
        alpha = (100 - framesLeft) * 3;
    P_FaceSprite(pos, 5.0f, isin(frameNm << 10) * 250.0f + 8000.0f, 0xFF, 0x96, 0, alpha, haloTexture2, 0, 0);
    for (int i = 0; i < 1; i++) {
        inSphere(this, &vel);
        vel *= 2.0f;
        vel.z += 4.8f;
        inSphere(this, &at);
        at *= 2.0f;
        if (at.z < 0.0f)
            at.z = -at.z;
        at.x += pos.x;
        at.y += pos.y;
        at.z += pos.z;
        P_AddParticle(&fireParticle_007D5FC0, &at, &vel, 0.0f);
    }
    if (--framesLeft <= 0)
        delete this;
}

// The number (or text) that floats up from a hit, projected to the screen: not at all with the damage display off; f8C 1 is the
// text of a heal-like effect (reddish, lifted and bouncing), `hidden` hides it, f84 picks the colour of the text otherwise.
void FlyingText::msg_draw()
{
    if (!damageDisplayOn)
        return;
    Point3 at;
    Point3 screen;
    Point3 *p;
    at.x = pos.x;
    at.y = pos.y;
    at.z = pos.z + 72.0f;
    if (f8C == 1) {
        fontStart(defaultFont, 5, (alpha << 24) | 0x602060, -1);
        offsetX = 5;
        at.z += 60.0f;
    } else {
        if (hidden == 1)
            return;
        if (f84)
            fontStart(defaultFont, 5, (alpha << 24) | 0x8080, -1);
        else
            fontStart(defaultFont, 5, (alpha << 24) | 0x323C3C, -1);
    }
    p = &screen;
    float w = matTransform(p,&worldViewMatrix, &at);
    float scale = 1.0f / w;
    p->x *= scale;
    screen.y *= scale;
    screen.z *= scale;
    if (wide)
        fontPrintCenteredu(offsetX + (int)(screen.x * 0.5f) + 0x140, offsetY + (int)screen.y + 0xE0, wtext, 1000000);
    else
        fontPrintCentered(offsetX + (int)(screen.x * 0.5f) + 0x140, offsetY + (int)screen.y + 0xE0, (char *)text, 10000);
    fontEnd();
}

// Every `period` frames the trap shoots: kind 0 a spray of sparks along its heading, kind 1 a random one of five arrows (with its
// swish sound) fanned 500 units around the heading.
void MissileTrap::msg_run()
{
    if (frameNm % period == 0) {
        if (kind == 0) {
            Point3 vel(icos(heading) * 240.0f, isin(heading) * 240.0f, 0);
            new (blockAlloc(sizeof(Sparks))) Sparks(pos, vel, 0, 0, 0, 25, 12, 0, 80);
        } else if (kind == 1) {
            int ang = heading;
            ang += eRand() % 1000 - 500;
            Point3 vel(icos(ang) * 4.0f * 100.0f, isin(ang) * 4.0f * 100.0f, (int)(eRand() % 60) - 30);

            char name[0x40];
            sprintf(name, "swsh_arrow%d.anm", eRand() % 5 + 1);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(0, (_modelHeader *)item::globalItem[0].resource0, (_texture *)item::globalItem[0].resource1, pos, vel, ang - 0x4000, 0, 0, 0, 2, 8, 0, 0, 100, 4, 0);
        }
    }
}

// Draft of an explosion of `scale` (1 = a fireball): a burst of 44 ball particles flung from a sphere of 9.8 * scale around it,
// then scale * 16 sparks that fly out (1.89 * scale), fall (0.02 per frame, in double arithmetic) and leave a trail particle each
// frame for 40 frames, all within this one call.
void makeExplosion(Point3 pos, float scale)
{
    struct Spark {
        Point3 pos;
        Point3 vel;
    };
    int n = ROUND(scale * 0.5f * 32.0f);
    Spark sparks[120];
    for (int i = 0; i < 44; i++) {
        Point3 at;
        randomInSphere(at);
        at *= scale * 9.8f;
        Point3 dir = at;
        normalize3(dir);
        Point3 vel;
        scaleTo(&vel, &dir, scale * 2.06f);
        at += pos;
        P_AddParticle(&ballParticle_007D6010, &at, &vel, (int)eRandStep() * 0.0000152587890625f * 0.19f);
    }
    for (int i = 0; i < n; i++) {
        randomInSphere(sparks[i].vel);
        sparks[i].vel *= scale * 1.89f;
        sparks[i].pos = pos;
    }
    for (int frame = 0; frame < 40; frame++) {
        for (int i = 0; i < n; i++) {
            sparks[i].pos += sparks[i].vel;
            sparks[i].vel.z -= 0.02;
            Point3 v;
            randomInSphere(v);
            v *= scale * 1.54f;
            P_AddParticle(&trailParticle_007D6060, &sparks[i].pos, &v, frame * 0.025f);
        }
    }
}

extern ParticleDef disintoParticle;
extern ParticleDef blueDisintoParticle;
// A creature falls to dust: the sound, then motes at the points of its shadow like crispyCritterEffect's, blue ones with
// `blue`.
void disintegrationEffect(GameObject *o, _modelHeader *model, AnimationState *anim, Point3 at, short heading, float scale,
                          float drift, int blue)
{
    if (model) {
        float acc = 0.0f;
        o->flags |= 2;
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_dsrptn_afteraffct.anm"), at, 1.0f);
        int count = modelGetNmShadowPoints(model);
        for (int i = 0; i < count; i++) {
            Point3 p;
            float f;
            modelGetShadowPos(model, anim, at, heading, i, &p, &f, 0, scale);
            acc += f * f * f;
            while (acc > 0.0f) {
                acc -= 80900000000.0f;
                float s = f * 0.00001f * 35.35f;
                Point3 start = Point3(((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s);
                start += p;
                Point3 vel = Point3(((int)eRandStep() * 0.0000152587890625f - 0.5f) * 3.14f, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * 3.14f, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * 3.14f);
                if (drift != 0.0f) {
                    Point3 push(icos(heading) * drift, isin(heading) * drift, 0);
                    start += push;
                }
                if (blue)
                    P_AddParticle(&blueDisintoParticle, &start, &vel, (int)eRandStep() * 0.0000152587890625f * 0.4f);
                else
                    P_AddParticle(&disintoParticle, &start, &vel, (int)eRandStep() * 0.0000152587890625f * 0.4f);
            }
        }
    }
}

// The glow around a creature: its colour (fogs of two kinds, 4 numbers each) moves towards `to` (kind 0) or back to nothing
// (kind 2) over `seconds`, then a halo stands at every point of its shadow, pushed along the heading by `drift`.
void fxRunCreatureGlow(GameObject *o, _modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state,
                       float size, float scale, float drift, short *to, short *to2, int kind, float seconds, int depth)
{
    if (gameCloseToCamera(&at) && model) {
        int count = modelGetNmShadowPoints(model);
        if (count) {
            Point3 push(icos(heading) * drift, isin(heading) * drift, 0);
            at += push;
            if (o && (o->flags & 0x20)) {
                Creature *c = (Creature *)o;
                float fog[4];
                float light[4];
                for (int i = 0; i < 4; i++) {
                    fog[i] = to[i];
                    light[i] = to2[i];
                }
                if (kind == 0) {
                    for (int i = 0; i < 4; i++) {
                        c->glowColor[i] += light[i] / (seconds * 60.0f);
                        c->ambientOffset[i] += fog[i] / (seconds * 60.0f);
                        if (c->ambientOffset[i] > fog[i])
                            c->ambientOffset[i] = fog[i];
                        if (c->glowColor[i] > light[i])
                            c->glowColor[i] = light[i];
                    }
                } else if (kind == 2) {
                    for (int i = 0; i < 4; i++) {
                        c->glowColor[i] -= light[i] / (seconds * 60.0f);
                        c->ambientOffset[i] -= fog[i] / (seconds * 60.0f);
                        if (c->ambientOffset[i] < 0.0f)
                            c->ambientOffset[i] = 0.0f;
                        if (c->glowColor[i] < 0.0f)
                            c->glowColor[i] = 0.0f;
                    }
                }
                for (int i = 0; i < count; i++) {
                    Point3 p;
                    float f;
                    modelGetShadowPos(model, anim, at, heading, i, &p, &f, 0, scale);
                    P_FaceSprite(p, -12.856f, isin(frameNm << 10) * 250.0f + 10000.0f - 2013.0f + (float)depth, (int)c->glowColor[0], (int)c->glowColor[1], (int)c->glowColor[2], (int)c->glowColor[3], haloTexture2, frameNm << 6, 3);
                }
            }
        }
    }
}

// Burns a creature to a crisp: embers at its shadow points, as many as the cubed size of the point's neighbourhood allows,
// flung out with a random velocity and pushed sideways by `drift` along the heading when that is not 0.
void crispyCritterEffect(GameObject *o, _modelHeader *model, AnimationState *anim, Point3 at, short heading, float scale,
                         float drift)
{
    if (model) {
        float acc = 0.0f;
        o->flags |= 2;
        int count = modelGetNmShadowPoints(model);
        for (int i = 0; i < count; i++) {
            Point3 p;
            float f;
            modelGetShadowPos(model, anim, at, heading, i, &p, &f, 0, scale);
            acc += f * f * f;
            while (acc > 0.0f) {
                acc -= 80900000000.0f;
                float s = f * 0.00001f * 35.35f;
                Point3 start = Point3(((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s);
                start += p;
                Point3 vel = Point3(((int)eRandStep() * 0.0000152587890625f - 0.5f) * 3.14f, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * 3.14f, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * 1.14f);
                if (drift != 0.0f) {
                    Point3 push(icos(heading) * drift, isin(heading) * drift, 0);
                    start += push;
                }
                P_AddParticle(&crispyCritterParticle, &start, &vel, 0.0f);
            }
        }
    }
}

// Draft of the wall shooter: it runs every frame while a player is within 720 units, else on the medium list. Every `period` frames
// (or while one of its four arrow counters runs) it looks along each of the four directions (a 192 wide, 720 long box) for
// something with bit 0x40 set and a clear line to it; kind 0 sprays sparks, kind 1 (when that direction's counter is a
// multiple of 8) shoots a random arrow with its swish sound, and counts the counter down.
inline float distSqOf(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

void Shooter::msg_run()
{
    int near = 0;
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].creature && distSqOf(pos, player[i].creature->pos) < 518400.0f)
            near = 1;
    }
    if (near != playerNear) {
        if (near)
            objectAddToRunList(this);
        else
            objectAddToMediumRunList(this);
    }
    playerNear = near;
    float width = 96.0f;        // of the lane it watches in each direction, half
    float reach = 720.0f;
    if (kind == 1) {
        if (frameNm % period == 0) {
            for (int i = 0; i < 4; i++) {
                if (arrowsLeft[i] == 0)
                    arrowsLeft[i] = 40;
            }
        }
    }
    if (frameNm % period == 0 || arrowsLeft[0] + arrowsLeft[1] + arrowsLeft[2] + arrowsLeft[3] != 0) {
        for (int dir = 0; dir < 4; dir++) {
            Point3 ray(0, 0, 0);
            Point3 lo(pos.x, pos.y, pos.z - 60.0f);
            Point3 hi(pos.x, pos.y, pos.z + 60.0f);
            if (dir == 0) {
                lo.y -= width;
                hi.x += reach;
                hi.y += width;
                heading = 0;
                ray.x = 1.0f;
            } else if (dir == 1) {
                lo.x -= width;
                lo.y -= reach;
                hi.x += width;
                heading = -0x4000;
                ray.y = -1.0f;
            } else if (dir == 2) {
                lo.x -= reach;
                lo.y -= width;
                hi.y += width;
                heading = -0x8000;
                ray.x = -1.0f;
            } else {
                lo.x -= width;
                hi.x += width;
                hi.y += reach;
                heading = 0x4000;
                ray.y = 1.0f;
            }
            GameObject *found[256];
            objectFindInBox(lo, hi, found, 0x100);
            for (int i = 0; found[i]; i++) {
                if (!(found[i]->flags & 0x40))
                    continue;
                Point3 from(pos.x + icos(heading) * 36.0f, pos.y + isin(heading) * 36.0f, pos.z);
                if (worldHitscan(world, from, ray, 48.0f, 0) != -1.0f)
                    continue;
                if (kind == 0) {
                    Point3 vel(icos(heading) * 240.0f, isin(heading) * 240.0f, 0.0f);
                    Point3 at(pos.x + icos(heading) * 34.0f, pos.y + isin(heading) * 34.0f, pos.z);
                    int n = 25;
                    if (levelFlags & 0x8000)
                        n = 60;
                    new (blockAlloc(sizeof(Sparks))) Sparks(at, vel, 0, 0, 0, n, 12, 0, 80);
                } else if (kind == 1) {
                    if (arrowsLeft[dir]) {
                        if (!(arrowsLeft[dir] % 8)) {
                            int ang = heading;
                            ang += eRand() % 1000 - 500;
                            Point3 vel(icos(ang) * 4.0f * 100.0f, isin(ang) * 4.0f * 100.0f, (int)(eRand() % 60) - 30);
                            Point3 at(pos.x + icos(heading) * 22.0f, pos.y + isin(heading) * 22.0f, pos.z);
                            char name[0x40];
                            sprintf(name, "swsh_arrow%d.anm", eRand() % 5 + 1);
                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
                            int a = 1;
                            int b = 6;
                            if (levelFlags & 0x8000) {
                                a = 10;
                                b = 34;
                            }
                            new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(0, (_modelHeader *)item::globalItem[0].resource0,
                                    (_texture *)item::globalItem[0].resource1, at, vel,
                                    ang - 0x4000, 0, 0, 0, a, b, 0, 0, 10, 4, 0);
                        }
                        if (arrowsLeft[dir] != 0)
                            arrowsLeft[dir]--;
                    }
                }
            }
        }
    }
}

static inline void set(Point3 *p, float x, float y, float z) { p->x = x; p->y = y; p->z = z; }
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

static inline Point3 times(Point3 a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

static inline int roundTo(float f) { return (int)(f >= 0.0f ? f + 0.5f : f - 0.5f); }

// A burning creature's flames: two passes over random points of its model's shadow, first fire (budget 16.59 per unit of
// `intensity`) then smoke (3.76 per unit); at each point it throws sparks for as long as the point's size (squared) lasts, each
// started at a random spot around the point and flung in a random direction (10 for fire, 9 for smoke) with a random particle parameter.
void fxRunCreatureFire(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float f0,
                       float intensity, float drift, float f3)
{
    if (!gameCloseToCamera(&at))
        return;
    if (!model)
        return;
    // Retail proves that a block ended here (the model is read from the stack again at 0x1DAD7C although $v0 still holds it), not what it said:
    // f0 is not used below, so nothing of this is left. The words are those of fxRunCreatureFireBurst and fxRunCreatureShock, which clamp the
    // same parameter in the same place.
    if (f0 > 1.0f)
        f0 = 1.0f;
    int count = modelGetNmShadowPoints(model);
    if (!count)
        return;
    int pass = 0;
    int n = roundTo(intensity * 16.593588f);
again:      // not a loop statement: the compiler would align its head with nops, and retail has none here
        for (int i = 0; i < n; i++) {
            Point3 p, vel, push;
            float f;
            modelGetShadowPos(model, anim, at, heading, (int)eRandStep() % count, &p, &f, 0, intensity);
            set(&push, icos(heading) * drift, isin(heading) * drift, 0.0f);
            p += push;
            for (float left = f * f; left > 0.0f; left -= 114511400.0f) {
                float s = f * 1.00597f * 0.0001f;
                Point3 start(((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s);
                p += start;
                float life;
                if (pass == 0) {
                    vel = times(sphere(), 10.0f);
                    life = 0.3f;
                    P_AddParticle(&cFireParticle, &p, &vel, (int)eRandStep() * 0.0000152587890625f * life);
                } else {
                    vel = times(sphere(), 9.0f);
                    life = 0.3f;
                    P_AddParticle(&cSmokeParticle, &p, &vel, (int)eRandStep() * 0.0000152587890625f * life);
                }
            }
        }
        if (pass == 0) {
            n = roundTo(intensity * 3.760938f);
            pass++;
            goto again;
        }
}

// The shimmer of an elemental creature: a particle at every sixth point of the shadow of its model (counting down), pushed
// sideways by `drift` along its heading when that is not 0. Only when the creature is close to the camera.
void fxRunCreatureShimmer(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state,
                          float scale, float drift)
{
    if (!gameCloseToCamera(&at))
        return;
    if (!model)
        return;
    int i = modelGetNmShadowPoints(model) - 1;
    if (i == 0)
        return;
    for (; i >= 0; i -= 6) {
        Point3 p;
        float f;
        modelGetShadowPos(model, anim, at, heading, i, &p, &f, 0, scale);
        Point3 vel = Point3(0.0f, 0.0f, 0.0f);
        if (drift != 0.0f) {
            Point3 push = Point3(icos(heading) * drift, isin(heading) * drift, 0);
            p += push;
        }
        P_AddParticle(&shimmerElementalParticle, &p, &vel, 0.0f);
    }
}

// Draft, 114/222 aligned, 0x370 vs 0x378: retail tests the budget only after each spark (`if (acc > 0) do {...} while (budget > 0
// && acc > 0)`, which came out smaller, 0x360) and orders the additions of the start point differently. Same shape as
// crispyCritterEffect.
// Draft of a fire elemental's burst of sparks (like crispyCritterEffect): while the budget (`amount` of 113) lasts, picks a random
// point of the shadow of its model and throws sparks there for as long as the size of that point (squared, kept in the state)
// lasts, each with a random start around the point, a random velocity and a random particle parameter.
void fxRunCreatureFireBurst(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state,
                            float amount, float scale, float drift)
{
    // The start of FxCreatureState (still padding in creature.h; naming the fields there no longer moves Creature::msg_poke).
    struct BurstState {
        int point;
        float left;
    } *burst = (BurstState *)state;
    if (!gameCloseToCamera(&at))
        return;
    if (!model)
        return;
    if (amount > 1.0f)
        amount = 1.0f;
    int budget = (int)(amount * 113.0f);
    int count = modelGetNmShadowPoints(model);
    if (!count)
        return;
    Point3 push(icos(heading) * drift, isin(heading) * drift, 0);
    at += push;
    while (budget > 0) {
        Point3 p;
        float f;
        burst->point = (int)eRandStep() % count;
        modelGetShadowPos(model, anim, at, heading, burst->point, &p, &f, 0, scale);
        burst->left = f * f;
        while (burst->left > 0.0f) {
            burst->left -= 28315000.0f;
            budget--;
            float s = f * 0.00001f * 35.35f;
            Point3 start(((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * s);
            start += p;
            Point3 vel(((int)eRandStep() * 0.0000152587890625f - 0.5f) * 40.6f, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * 40.6f, ((int)eRandStep() * 0.0000152587890625f - 0.5f) * 40.6f);
            P_AddParticle(&fireElementalBurstParticle, &start, &vel, (int)eRandStep() * 0.0000152587890625f * 0.4f);
            if (budget <= 0)
                break;
        }
    }
}

// Draft of the shock effect on a creature: three lightning bolts between random points of its model's shadow (kept in the state as
// two point numbers and the bolt's id, 8 bytes each from state + 8). A bolt is re-rolled when it has none or 20000 in 65536 of the
// time, otherwise it follows its two points, and each end spits a spark (and every tenth time a puff of smoke).
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width);
void fxRunCreatureShock(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float f0,
                        float scale, float drift, unsigned int color)
{
    if (gameCloseToCamera(&at) && model) {
        int count = modelGetNmShadowPoints(model);
        if (count) {
            float f;
            if (f0 > 1.0f)
                f0 = 1.0f;
            struct ShockState {
                char pad00[8];
                struct Bolt {
                    short p;
                    short q;
                    int id;
                } bolts[3];
            } *s = (ShockState *)state;
            for (int i = 0; i < 3; i++) {
                if (s->bolts[i].id == 0 || eRandStep() < 20000) {
                    Point3 from, to;
                    s->bolts[i].id = 0;
                    s->bolts[i].p = (int)eRandStep() % count;
                    s->bolts[i].q = (int)eRandStep() % count;
                    modelGetShadowPos(model, anim, at, heading, s->bolts[i].p, &from, &f, 0, scale);
                    modelGetShadowPos(model, anim, at, heading, s->bolts[i].q, &to, &f, 0, scale);
                    if (drift != 0.0f) {
                        Point3 push(icos(heading) * drift, isin(heading) * drift, 0);
                        from += push;
                        to += push;
                    }
                    s->bolts[i].id = P_StartLightning(from, to, 207, 4, 7.78f, 4.47f, color);
                } else {
                    if (count < s->bolts[i].p)
                        s->bolts[i].p = 0;
                    if (count < s->bolts[i].q)
                        s->bolts[i].q = 0;
                    Point3 from, to;
                    modelGetShadowPos(model, anim, at, heading, s->bolts[i].p, &from, &f, 0, scale);
                    modelGetShadowPos(model, anim, at, heading, s->bolts[i].q, &to, &f, 0, scale);
                    if (drift != 0.0f) {
                        Point3 push(icos(heading) * drift, isin(heading) * drift, 0);
                        from += push;
                        to += push;
                    }
                    P_MoveLightning(s->bolts[i].id, from, to, (int)(f0 * 94.0f), -1);
                    Point3 v;
                    randomInSphere(v);
                    v *= 21.6f;
                    v.z += 1.633f;
                    P_AddParticle(&ballSparkParticle_007D6330, &from, &v, 0.0f);
                    if (eRandStep() % 10 == 0) {
                        v *= 0.25f;
                        P_AddParticle(&ballSmokeParticle_007D6380, &from, &v, 0.0f);
                    }
                    Point3 w;
                    randomInSphere(w);
                    w *= 21.6f;
                    w.z += 1.633f;
                    P_AddParticle(&ballSparkParticle_007D6330, &to, &w, 0.0f);
                    if (eRandStep() % 10 == 0) {
                        w *= 0.25f;
                        P_AddParticle(&ballSmokeParticle_007D6380, &to, &w, 0.0f);
                    }
                }
            }
        }
    }
}

extern "C" int abs(int);
// The distance of two points on the ground.
inline float flatDistanceOf(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

// Which way the tip of a weapon is moving: the heading of its motion since the last frame (from the position of the weapon's
// attachment point on the holder), or the holder's own heading when it barely moves sideways.
int fxGetWeaponMotion(_modelHeader *weapon, fxWeaponState *state, Point3 at, short heading, _modelHeader *holder,
                      AnimationState *anim, int attach)
{
    Matrix34 mat;
    Matrix34 turn;
    modelGetAttachmentMatrix(holder, anim, weapon->weaponAttach + attach, &mat, 1.0f);
    matMakeTransYaw(&turn, at, heading + 0x4000);
    matMul(&mat, &mat, &turn);
    Point3 now(mat.m[9], mat.m[10], mat.m[11]);
    Point3 before(state->prevTip.x, state->prevTip.y, state->prevTip.z);
    Point3 d = now - before;
    if (flatDistanceOf(now, before) < abs((int)d.z))
        return heading;
    return iatan2(d.y, d.x);
}

// A falling ice chunk: counts its frames down and draws itself spinning around the vertical axis.
void IceChunk::msg_run()
{
    Matrix34 mat;
    framesLeft--;
    matMakeTrans(&mat, pos);
    matRot(&mat, 2, frameNm * 128);
    matScale(&mat, 0.8f, 0.8f, 1.0f);
    _modelHeader *model = (_modelHeader *)lumpFindResource("equipmnt.lmp", "icechunk.vif");
    _texture *tex = (_texture *)lumpFindResource("equipmnt.lmp", "icechunk.tex");
    modelDraw(model, tex, 5, pos, &mat, 0, -1, 0, 0);
}

// A creature turning to ice: twenty ice chunks, one every twentieth of the way round the points of its model's shadow, pushed
// sideways by `drift` along its heading when that is not 0.
void fxRunCreatureIce(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float f0,
                      float scale, float drift)
{
    int count = 20;
    int idx = 0;
    int step = modelGetNmShadowPoints(model) / count;
    for (; count > 0; count--) {
        Point3 p;
        float f;
        idx = (idx + step) % modelGetNmShadowPoints(model);
        modelGetShadowPos(model, anim, at, heading, idx, &p, &f, 0, scale);
        if (drift != 0.0f) {
            Point3 push(icos(heading) * drift, isin(heading) * drift, 0);
            p += push;
        }
        new (blockAlloc(sizeof(IceChunk))) IceChunk(p, 0);
    }
}

// A creature turning to ice: the shatter sound, then `n` ice chunks (of random look) at the points of its model's shadow, stepping
// through them evenly, pushed sideways by `drift` along its heading when that is not 0.
void fxCreatureToIce(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float n,
                     float scale, float drift)
{
    int idx = 0;
    int count = (int)n;
    int step = modelGetNmShadowPoints(model) / count;
    char name[64];
    sprintf(name, "expl_ice%d.anm", (unsigned)syncRand() % 3 + 1);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), at, 1.0f);
    if (step == 0)
        return;
    for (; count > 0; count--) {
        Point3 p;
        float f;
        idx = (idx + step) % modelGetNmShadowPoints(model);
        modelGetShadowPos(model, anim, at, heading, idx, &p, &f, 0, scale);
        int look = 2;
        int r = (unsigned short)((unsigned)syncRand() % 10);
        if (r == 0)
            look = 2;
        else if (r < 3)
            look = 3;
        else if (r >= 3)
            look = 4;
        if (drift != 0.0f) {
            p += Point3(icos(heading) * drift, isin(heading) * drift, 0.0f);
        }
        new (blockAlloc(sizeof(LooseIceChunk))) LooseIceChunk(p, look);
    }
}

// Turns a weapon into dust: three dust particles at each point of its shadow, thrown out in random directions.
void fxWeaponToDust(_modelHeader *holder, _modelHeader *weapon, AnimationState *anim, Point3 at, short heading, float scale,
                    float unused, int attach)
{
    Matrix34 mat;
    Matrix34 turn;
    modelGetAttachmentMatrix(holder, anim, weapon->weaponAttach + attach, &mat, scale);
    matMakeTransYaw(&turn, at, heading + 0x4000);
    matMul(&mat, &mat, &turn);
    int count = modelGetNmShadowPoints(weapon);
    for (int i = 0; i < count; i++) {
        Point3 p;
        float f;
        modelGetShadowPos(weapon, &mat, i, &p, &f);
        for (int k = 0; k < 3; k++) {
            Point3 dir;
            inSphere(&dir);
            dir.x *= 3.45f;
            dir.y *= 3.45f;
            dir.z = dir.z * 3.45f - 4.0f;
            Point3 start;
            start.x = (float)((int)(eRandStep() % 6) - 3) + p.x;
            start.y = (float)((int)(eRandStep() % 6) - 3) + p.y;
            start.z = (float)((int)(eRandStep() % 6) - 3) + p.z;
            P_AddParticle(&fxDust, &start, &dir, 0.0f);
        }
    }
}

// What is left of the ball lightning effect: only a big local buffer.
void fxRunBallLightning(fxBallLightningState *state, GameObject *from, GameObject *to, Point3 at, float size, int a, int b)
{
    char scratch[0x320];
}

void PhIce::msg_run()
{
    Point3 drift;
    drift.x = body.vel.x * body.invMass;
    drift.y = body.vel.y * body.invMass;
    drift.z = body.vel.z * body.invMass;
    if (age++ < 90) {
        if ((eRand() & 7) == 0)
            P_AddParticle(&flyingIcePuffParticle, &pos, &drift, 0.0f);
    }
    if (touching && hits < 3) {
        for (int i = 0; i < 30; i++) {
            Point3 vel = scaled(randomUnitDirection(this), (int)eRand() * 0.0000152587890625f * 20.0f);
            vel.z *= 0.25;
            if (vel.z < 0.0f)
                vel.z = -vel.z;
            vel.x += drift.x;
            vel.y += drift.y;
            P_AddParticle(&iceHitParticle, &pos, &vel, 0.0f);
        }
        hits++;
    }
    PhProp::msg_run();
}

// Draft, 135/219 aligned, 0x34c vs 0x374, built with --cflag=-finline-functions (retail inlines PhIce's constructor here, see the
// progress log). Retail reloads x, y, z from `vel` after the random loop and computes the sum of squares again for the rsqrt
// (ours reuses the loop test's value), numbers the model / counter registers the other way round and keeps the vapour particle's
// address in s6. Once the ice sheet
// of the level has been broken, the block shatters into one flying piece of ice for every second part of its model (each
// with a random velocity and a trail of vapour puffs thrown in random directions), and deletes itself.
void Ice::msg_run()
{
    Point3 vel;
    if (scriptGetGameState("iceSheetBroken")) {
        _modelHeader *model = (_modelHeader *)lumpFindResource(lumpName, f58);
        for (int i = 0; i < model->nmParts; i += 2) {
            PhIce *chunk = new (blockAlloc(sizeof(PhIce))) PhIce(pos, lumpName, f58, f5C, 1 << i, 0x614);
            if (chunk) {
                chunk->f234 = 0x14;
                chunk->speed.x = ((int)eRand() * 0.0000152587890625f - 0.5f) * 5.0f;
                chunk->speed.y = -100.0f - (int)eRand() * 0.0000152587890625f * 200.0f;
                chunk->speedZ = (int)eRand() * 0.0000152587890625f * 200.0f + 100.0f;
                chunk->initStuff(0x614);
            }
            for (int j = 0; j < 1; j++) {
                inSphere(this, &vel);
                vel *= 1.0f / sqrtf(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z);
                float speed = (int)eRand() * 0.0000152587890625f * 10.0f;
                vel *= speed * 35.0f;
                vel.z = 0.0f;
                vel.x *= 0.005f;
                if (vel.y > 0.0f)
                    vel.y = -vel.y;
                P_AddParticle(&vaporParticle, &chunk->pos, &vel, 0.0f);
            }
        }
        delete this;
    }
}

// Draft, same size (0x31c), 174/199 aligned: only the stack slots (retail puts the Point3 temporary of the result at 0x50 and
// `off` at 0x60, ours the other way round) and the order of the two constants held in registers differ.
// A splash of 407 droplets at `at`: each one starts at a random point of a disc of radius 19.11 around it and flies with a random
// velocity (flattened sideways, thrown upwards), its particle parameter shrinking the faster it goes up.
void fxWaterSplash(Point3 at, float unused)
{
    for (int i = 0; i < 407; i++) {
        Point3 vel = randomBallPoint();
        Point3 p = randomBallPoint();
        p.z = 0.0f;
        p = p * 19.11f + at;
        vel.x *= 40.4f;
        vel.y *= 40.4f;
        vel.z = (vel.z + 1.2f) * 14.4f;
        P_AddParticle(&splashParticle_0042AE10, &p, &vel, 1.0f - vel.z * 3.03f * 0.01f);
    }
}

extern Point3 worldCameraPos;
extern ParticleDef flameParticle;
extern ParticleDef sparkParticle_007D6830;
extern ParticleDef smokeParticle_007D68D0;
extern ParticleDef smokeParticleSmall;
// The smoke, the flames and the two sparks something that flies along burning leaves behind it: at `pos`, going with a part of
// its speed `vel`, `amount` times as much; the smoke lies a step back with `behind`, and is thin near the camera.
void fxFlyingFire(Point3 *pos, Point3 *vel, float spread, float amount, bool behind)
{
    if (!gameCloseToCamera(pos))
        return;
    int near = 0;
    if (!gameCam->zoomLevel) {
        float dx = pos->x - worldCameraPos.x;
        float dy = pos->y - worldCameraPos.y;
        if (dx * dx + dy * dy < 209764.0f)
            near = 1;
    }
    int n = ROUND(amount * 3.0f);
    Point3 v;
    Point3 at;
    Point3 from;
    if (behind)
        from = *pos - *vel * 2.0f;
    else
        from = *pos;
    for (int i = 0; i < n; i++) {
        v = *vel * 0.75f + pointInSphere() * 4.0f;
        at = from + pointInSphere() * spread;
        if (near)
            P_AddParticle(&smokeParticleSmall, &at, &v, 0.0f);
        else
            P_AddParticle(&smokeParticle_007D68D0, &at, &v, 0.0f);
    }
    n = ROUND(amount * 10.0f);
    for (int i = 0; i < n; i++) {
        v = *vel * 0.5f;
        at = *pos + pointInSphere() * spread;
        P_AddParticle(&flameParticle, &at, &v, 0.0f);
    }
    for (int i = 0; i < 2; i++) {
        v = *vel * 0.5f + pointInSphere() * 4.0f;
        at = *pos + pointInSphere() * (spread + 2.0f);
        P_AddParticle(&sparkParticle_007D6830, &at, &v, 0.0f);
    }
}

// Every 20 frames the fire burns what it touches: a player (attribute 0x15 worth 2 or 3 on the two harder difficulties, 1 otherwise)
// or a creature (worth 8); nothing when the fire's owner is a player and the victim is one too.
void LooseFire::msg_collision(GameObject *other)
{
    if (frameNm % 20 != 0)
        return;
    __listNode *node = owner.first;
    if (node && (((GameObject *)node->object)->flags & 0x40)) {
        if (other->flags & 0x40)
            return;
    }
    item::description desc;
    if (other->flags & 0x40) {
        if (gameDifficulty == 2)
            giveAttribute(&desc, 0x15, 2, 2, 0);
        else if (gameDifficulty == 3)
            giveAttribute(&desc, 0x15, 3, 3, 0);
        else
            giveAttribute(&desc, 0x15, 1, 1, 0);
    } else if (other->flags & 0x20) {
        giveAttribute(&desc, 0x15, 8, 8, 0);
    }
    gameAttackResolver(other, 0, 0.0f, 0.0f, 10000000, 0, 0, 0x100C040, &desc, false);
}

// The `short size` of FireEffect is read signed (`lh`). A flickering flame: two sprites, an orange one on top of a glowing
// yellow halo; both fade out over the last 32 frames.
void FireEffect::msg_draw()
{
    char name[32];
    sprintf(name, "fire%d.tex", picture);
    ResourceMap map("fx.lmp", name);
    _texture *tex = (_texture *)map.get();
    int alpha = 128;
    if (framesLeft != 0 && framesLeft < 32)
        alpha -= (32 - framesLeft) * 4;
    int halo = 48;
    P_FaceSprite(pos + Point3(0, 0, 8.0f), 5.0f, size + isin(frameNm << 10) * 250.0f, 0x8B, 0x64, 0x6A, alpha, tex, 0x2000, 3);
    if (alpha < 48)
        halo = alpha;
    P_FaceSprite(pos + Point3(0, 0, 8.0f), 10.0f, (size + 5000) + isin(frameNm << 10) * 250.0f, 0xFF, 0x96, 0, halo, haloTexture2, 0, 2);
}

// Until endFrame it puffs out strength / 10 gas particles a frame from random points within cloudRadius units (the radius grows towards strength);
// every 30 frames it poisons (attribute 0x17 worth poison) everything in its box that its owner considers an enemy.
void poisonGasSpell::msg_run()
{
    if (frameNm < endFrame) {
        if (cloudRadius < (float)strength)
            cloudRadius += 0.5f;
        for (int i = 0; i < strength / 10; i++) {
            Point3 vel, at;
            inSphere(this, &at);
            at *= cloudRadius;
            at += pos;
            inSphere(this, &vel);
            vel *= 5.0f;
            P_AddParticle(&gasParticle, &at, &vel, 0.0f);
        }
        if (frameNm % 30 == 0 && this->owner.first) {
            GameObject *list[64];
            float r = (float)(int)cloudRadius;
            Point3 lo(pos.x - r, pos.y - r, pos.z - r);
            Point3 hi(pos.x + r, pos.y + r, pos.z + r);
            objectFindInBox(lo, hi, list, 64);
            for (int i = 0; list[i]; i++) {
                GameObject *o = list[i];
                Creature *owner = (Creature *)this->owner.first->object;
                if (owner->isEnemy(o)) {
                    item::description desc;
                    setAttribute(&desc, 0x17, poison, poison, 0);
                    gameAttackResolver(o, 0, 0.0f, 0.0f, 100000, 0, 0, 0x1000040, &desc, false);
                }
            }
        }
    } else {
        delete this;
    }
}

// Until it ends, the cloud puffs out strength / 10 dust particles a frame from random points within cloudRadius units (the radius
// grows towards strength); every second it hurts everything in its box (damage damage), except Cyclopes when hurtsCyclops is 0.
void dustCloud::msg_run()
{
    if (frameNm < endFrame) {
        if (cloudRadius < (float)strength)
            cloudRadius += 0.5f;
        for (int i = 0; i < strength / 10; i++) {
            Point3 vel;
            Point3 at;
            inSphere(this, &at);
            at *= cloudRadius;
            at += pos;
            inSphere(this, &vel);
            vel *= 5.0f;
            P_AddParticle(&hitParticleDust2_007D69C0, &at, &vel, 0.0f);
        }
        if (frameNm % 60 == 0) {
            GameObject *list[64];
            float r = (float)(int)cloudRadius;
            Point3 lo(pos.x - r, pos.y - r, pos.z - r);
            Point3 hi(pos.x + r, pos.y + r, pos.z + r);
            objectFindInBox(lo, hi, list, 64);
            for (int i = 0; list[i]; i++) {
                GameObject *o = list[i];
                if (hurtsCyclops || !(typeid(*o) == typeid(Cyclops)))
                    gameAttackResolver(o, 0, (float)damage, (float)damage, 100000, 0, 0, 0x5000040, 0, false);
            }
        }
    } else {
        delete this;
    }
}

// A shaft of light: its colour (red, green, blue) fades in over the first 30 frames of its life and out over the last 30; the
// ambient light takes the faded colour and the model of the cylinder is drawn three times around the shaft, the first
// one scaled by the fade, the second turning the other way and the third faster.
void GlowingShaft::msg_draw()
{
    short color[4];
    float fade = 1.0f;
    float width;
    int n = framesLeft;
    if (n > life - 30) {
        fade = ((float)life - n) * 0.033333332f;
        color[0] = (int)(red * fade);
        color[1] = (int)(green * fade);
        color[2] = (int)(blue * fade);
    } else if (n < 30) {
        fade = n * 0.033333332f;
        color[0] = (int)(red * fade);
        color[1] = (int)(green * fade);
        color[2] = (int)(blue * fade);
    } else {
        color[0] = red;
        color[1] = green;
        color[2] = blue;
    }
    color[3] = 0;
    lightSetAmbientColor(color);
    _modelHeader *model = (_modelHeader *)lumpFindResource("fx.lmp", "cylinder.vif");
    _texture *tex = (_texture *)lumpFindResource("fx.lmp", "cylinder.tex");
    Matrix34 mat;
    width = 1.1369999f;
    float depth = -(fade + 2.965f);
    Point3 scale(width, 1.083f, depth);
    Point3 at = pos + Point3(0, 0, depth + 371.638f);
    matMakeTrans(&mat, at);
    matRot(&mat, 2, frameNm * 128);
    matScale(&mat, scale.x, scale.y, scale.z);
    modelDrawEffect(model, tex, 3, &mat, 2000.0f, 0, -1);
    matMakeTrans(&mat, at);
    matRot(&mat, 2, -frameNm * 145);
    matScale(&mat, scale.x + 0.2f, scale.y + 0.2f, scale.z + 0.2f);
    modelDrawEffect(model, tex, 3, &mat, 2000.0f, 0, -1);
    matMakeTrans(&mat, at);
    matRot(&mat, 2, frameNm * 630 / 4);
    matScale(&mat, scale.x + 0.4f, scale.y + 0.4f, scale.z + 0.4f);
    modelDrawEffect(model, tex, 3, &mat, 2000.0f, 0, -1);
    lightResetOptionalParams();
}

// Draws the shard (while its count is 0) with a little ambient light, turned a quarter around and stretched to twice its size
// along the first axis.
void FrostStormIceShard::msg_draw()
{
    Matrix34 mat;
    if (landed == 0) {
        short ambient[4] = {7, 7, 0x2B, 0x80};
        lightSetAmbientOffset(ambient);
        matIdent(&mat);
        matTrans(&mat, pos.x, pos.y, pos.z);
        matRot(&mat, 1, -0x3FFF);
        float size = scale * 0.5f;
        matScale(&mat, size + size, size, size);
        _modelHeader *model = (_modelHeader *)lumpFindResource("fx.lmp", "iceshard.vif");
        _texture *tex = (_texture *)lumpFindResource("fx.lmp", "iceshard.tex");
        modelDraw(model, tex, 3, pos, &mat, 0, -1, 0, 0);
        lightResetOptionalParams();
    }
}

// The shard falls (gravity -0.404) leaving a trail of frost particles, and shatters into a burst of them when it is within 16
// units of the floor, or when its time is up; after that it is deleted.
void FrostStormIceShard::msg_run()
{
    if (landed == 0 && expireFrame > frameNm) {
        vel.z += -0.403998971f;
        pos += vel;
        for (int i = 0; i < scale * scale * 4.0727011f / 120.0f; i++) {
            Point3 at;
            Point3 v;
            inSphere(this, &at);
            at *= 0.85400498f;
            at += pos;
            inSphere(this, &v);
            v *= 1.0780039f;
            P_AddParticle(&froststormParticle3, &at, &v, 0.0f);
        }
        if (pos.z - worldFindHeight(world, pos, radius) < 16.0f)
            landed = 1;
    } else {
        for (int i = 0; i < scale * scale * 4.0727011f; i++) {
            Point3 at;
            Point3 v;
            inSphere(this, &at);
            at *= 0.85400498f;
            at += pos;
            inSphere(this, &v);
            v *= 10.780039f;
            P_AddParticle(&froststormParticle3, &at, &v, 0.0f);
        }
        delete this;
    }
}

void lightAdd(Light *l);
__listNode *listOnewayLink(ListHead *a, ListHead *b, void *obj);
// NONMATCHING draft from the asm, 52/255 aligned, 0x2f4 vs 0x40c (retail inlines the LightEffect ctor and the Light stores
// are in another order; the constants D_00480984..98 are declared, not yet named): a blue light (radius `scale` * D_00480984, clamped to [79, 300]) that
// follows the caster; when the caster's state bits 5-6 are 01 a second, bigger light effect (inlined LightEffect ctor in
// retail, called here) lasts 80 frames. f60 is dir * D_00480998.
FrostStormSpell::FrostStormSpell(Point3 pos, int delay, float scale, int count, GameObject *owner, Point3 dir)
    : GameObject(pos, 0, 0),
      light(pos, 0, 128, 255, 150, maxF(79.0f, minF(300.0f, scale * 1.715958f)), 0.7f)
{
    flags |= 1;
    f54 = scale;
    if ((owner->flags & 0x20) && !(owner->flags & 0x40)) {
        f50 = (int)((float)frameNm + 40.499997f);
        f4C = f50 + delay;
        new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 12.0f), 0.0f, 128.0f, 255.0f, 100.0f, 0.0f, 128.0f, 255.0f, 100.0f, f54 * 2.0f, 0.0f, 0.65f, 1.34f, 0, 1);
    } else {
        f50 = 0;
        f4C = frameNm + delay;
    }
    radius = 0;
    f58 = 1.0f;
    f5C = count;
    f60 = dir * 0.016666666f;
    listOnewayLink(&f6C, LINKS(owner), owner);
    objectAddToRunList(this);
}

int soundPlaySequence(AnimationHeader *a, GameObject *o, float vol);
// The cloud darkens what is below it. A player's begins later than a monster's, with a light that flares up and sinks.
RainOfFireSpell::RainOfFireSpell(Point3 pos, int delay, float scale, int damage, GameObject *owner, Point3 dir, AnimationHeader *snd)
    : GameObject(pos, 0, 0),
      light(pos, -0x60, -0x60, -0x60, 0, maxF(79.0f, minF(300.0f, scale * 1.715958f)), 0.0f)
{
    flags |= 3;
    cloudRadius = scale;
    if ((owner->flags & 0x20) && !(owner->flags & 0x40)) {
        startFrame = (int)(frameNm + 40.499997f);
        endFrame = startFrame + delay;
        new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 12.0f), 255.0f, 128.0f, 0.0f, 100.0f, 255.0f, 128.0f, 0.0f, 100.0f, cloudRadius + cloudRadius, 0.0f, 0.65f,
                                                          1.34f, 0, 1);
    } else {
        startFrame = 0;
        endFrame = frameNm + delay;
    }
    radius = 0.0f;
    growth = 1.0f;
    this->damage = damage;
    vel = dir * 0.016666666f;
    sound = -1;
    if (snd)
        sound = soundPlaySequence(snd, this, 1.0f);
    listOnewayLink(&this->owner, LINKS(owner), owner);
    objectAddToRunList(this);
}
