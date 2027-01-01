// Unit main/FireBomblet.
#include "gameobject.h"
#include "light.h"
#include "item.h"
#include "math3d.h"
#include "vec.h"
#include "attribute.h"
inline float length3(const Point3 &a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }
inline float lengthSq(const Point3 &a) { return a.x * a.x + a.y * a.y + a.z * a.z; }

extern GameObject::resourceMap bombResMap[];
void objectAddToRunList(GameObject *o);

// A fire bomb dropper: "frequency" seconds (60 frames each, default 240 frames) between drops, from a random start.
FireBomb::FireBomb(Point3 pos, short heading, char **tags) : GameObject(pos, bombResMap, tags)
{
    radius = 60.0f;
    this->heading = heading;
    flags = 0x4001;
    scorchCount = 0;
    objectAddToRunList(this);
    if (findTagString("frequency", 0))
        period = findTagInt("frequency", 0) * 60;
    else
        period = 240;
    if (findTagString("skydrop", 0))
        skyDrop = findTagInt("skydrop", 0);
    else
        skyDrop = 0;
    if (findTagString("fireOK", 0))
        this->fireOK = findTagInt("fireOK", 0);
    else
        fireOK = 1;
    timer = syncRand() % this->period;
}

int gamePositionVisible(Point3 *p, float range);
void *blockAlloc(int size);

// Every period frames, if its position is visible, throws a FireBomblet from a random angle; with "skydrop" set it comes from
// 401 away with a velocity towards the dropper, otherwise from a random distance 332..717 and 1037 below with none.
void FireBomb::msg_run()
{
    if (timer++ == period) {
        timer = 0;
        if (!findTagString("script", 0) || scriptStart(findTagString("script", 0))) {
            if (gamePositionVisible(&pos, 960.0f)) {
                short a = heading + (int)((unsigned)syncRand() % 8123) - 4061;
                Point3 dir;
                dir.x = icos(a);
                dir.y = isin(a);
                dir.z = 0.0f;
                dir *= 1.0f / sqrtf(dot(dir, dir));
                Point3 at;
                if (skyDrop) {
                    Point3 vel;
                    at = pos + Point3(dir.x * 401.0f, dir.y * 401.0f, dir.z);
                    vel.z = -7.0339639f;
                    at.z += 357.0f;
                    vel.x = (pos.x - at.x) * 1.17998497f * 0.016666667f;
                    vel.y = (pos.y - at.y) * 1.17998497f * 0.016666667f;
                    void *p = blockAlloc(sizeof(FireBomblet));
                    if (p)
                        new (p) FireBomblet(pos, this->heading, (char *)&scorchCount, at, &vel, fireOK);
                } else {
                    int d = (unsigned)syncRand() % 386 + 332;
                    at = pos + Point3(dir.x * d, dir.y * d, dir.z);
                    at.z += -1037.0f;
                    void *p = blockAlloc(sizeof(FireBomblet));
                    if (p)
                        new (p) FireBomblet(pos, this->heading, (char *)&scorchCount, at, 0, fireOK);
                }
            }
        }
    }
}

FireBomblet::~FireBomblet() { lightDeactivate(&light); }

#include "lightset.h"

// Thrown from `pos` towards `target` (or with a given velocity), glowing orange; `owner` is the thrower.
FireBomblet::FireBomblet(Point3 target, short heading, char *owner, Point3 pos, Point3 *vel, int n)
    : GameObject(pos, bombResMap, 0),
      light(pos, 0xFF, 0x80, 0, -0x10, 120.0f, 0.0f)
{
    c28 = 12;
    radius = 12.0f;
    scorchCount = owner;
    flags = 0x4001;
    if (!vel) {
        thrown = 0;
        velocity.z = 16.0f;
        lowestZ = pos.z;
        velocity.x = (target.x - this->pos.x) * 0.267003f * 0.016666666f;
        velocity.y = (target.y - this->pos.y) * 0.267003f * 0.016666666f;
    } else {
        thrown = 1;
        velocity = *vel;
        lowestZ = target.z - (this->pos.z - target.z) * 3.0f;
    }
    this->heading = heading - 0x4000;
    tumbleSpeed = 0x269;
    voice = -1;
    parts = -1;
    leavesFire = n;
    falling = 0;
    flashed = 0;
    floorZ = 0;
    bounces = 0;
    tumble = 0;
    hold = 0;
    objectAddToRunList(this);
}

void matIdent(Matrix34 *m);
void matTrans(Matrix34 *m, float x, float y, float z);
void matRot(Matrix34 *m, int axis, short angle);
void matRot(Matrix33 *m, int axis, short angle);

// Same as FireBomblet::msg_draw, with the tumble angle at 0x5A and the draw flags in the 64-bit field at 0x68.
void FireBombletJr::msg_draw()
{
    Matrix34 mat;
    short amb[4] = {16, 16, 16, 0};
    lightSetAmbientOffset(amb);
    lightSetAmbientOnly();
    matIdent(&mat);
    matTrans(&mat, pos.x, pos.y, pos.z);
    matRot(&mat, 2, heading);
    matRot(&mat, 0, tumble);
    modelDraw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0, pos, &mat, 0, parts, 0, 0);
    lightResetOptionalParams();
}

static inline Point3 randomInSphere()
{
    Point3 v;
    float len;
    do {
        v.x = syncRand() * 0.0000152587890625f * 2.0f - 1.0f;
        v.y = syncRand() * 0.0000152587890625f * 2.0f - 1.0f;
        v.z = syncRand() * 0.0000152587890625f * 2.0f - 1.0f;
        len = v.x * v.x + v.y * v.y + v.z * v.z;
    } while (len > 1.0f);
    return v;
}

// Spawned by a FireBomblet at a random point within 5 of it, flung in a random direction at half the parent's level speed and a bit more, away
// from the way the parent was going, and rising with a random half to all of the parent's speed.
FireBombletJr::FireBombletJr(FireBomblet *parent) : GameObject(parent->pos + randomInSphere() * 5.0f, bombResMap, 0)
{
    Point3 dir(parent->velocity.x, parent->velocity.y, 0.0f);
    c28 = 6;
    Point3 up(0.0f, -1.0f, 0.0f);
    radius = 6.0f;
    flags = 0x4001;
    float len = length3(dir);
    heading = parent->heading + (int)((unsigned)syncRand() % 32000) - 0x4000;
    Matrix33 m;
    matIdent(&m);
    matRot(&m, 2, heading);
    matTransform(&velocity, &m, &up);
    float s = len * 0.5f + syncRand() * 0.0000152587890625f * 0.5f;
    velocity *= s;
    if (dot(velocity, parent->velocity) < 0.707f) {
        velocity.x = -velocity.x;
        velocity.y = -velocity.y;
    }
    velocity.z = parent->velocity.z * (syncRand() * 0.0000152587890625f * 0.5f + 0.5f);
    bounces = 0;
    tumble = 0;
    tumbleSpeed = (int)((syncRand() * 0.0000152587890625f + 0.5f) * 2615.0f);
    lowestZ = parent->lowestZ;
    leavesFire = parent->leavesFire;
    parts = 1 << (syncRand() & 3);
    objectAddToRunList(this);
}

extern char cutMode;
void *blockAlloc(int size);

// Each bounce halves its velocity and keeps it upwards; a lit one (leavesFire) sheds a small fire near itself every 37th frame.
void FireBombletJr::bounce()
{
    Point3 *v = &velocity;
    bounces++;
    float x = v->x;
    float y = v->y;
    float z = v->z;
    x *= 0.5f;
    y *= 0.5f;
    z *= 0.5f;
    v->x = x;
    v->y = y;
    v->z = z;
    if (velocity.z < 0.0f)
        velocity.z = -velocity.z;
    Point3 at;
    at.z = pos.z;
    if (leavesFire) {
        if (cutMode || frameNm % 37 == 0) {
            at.x = pos.x + ((syncRand() * 0.0000152587890625f - 0.5f) * (syncRand() * 0.0000152587890625f * 40.0f + 10.0f));
            at.y = pos.y + ((syncRand() * 0.0000152587890625f - 0.5f) * (syncRand() * 0.0000152587890625f * 40.0f + 10.0f));
            new (blockAlloc(sizeof(StaticFire))) StaticFire(at, 240.0f, (unsigned)syncRand() % 3 * 60 + 120, 0.5f);
        }
    }
}

void objectUpdateInGrid(GameObject *o);
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
void fxFlyingFire(Point3 *at, Point3 *dir, float a, float b, bool c);

// Flies under gravity (no faster than 7.03 down), tumbling. Bounces off the floor, but dies there when nearly still, and also below lowestZ;
// once it has bounced and falls at full speed it stops looking for the floor. Every 8th frame it burns whatever is in its box.
void FireBombletJr::msg_run()
{
    int dead = 0;
    int hit = 0;
    int done = 0;
    pos += velocity;
    velocity.z += -0.10973197f;
    if (velocity.z < -7.033964f) {
        velocity.z = -7.033964f;
        done = (signed char)bounces != 0;
    }
    objectUpdateInGrid(this);
    tumble += tumbleSpeed;
    if (!done) {
        float floor = worldFindHeight(world, pos, 4.0f) + radius;
        if (pos.z <= floor) {
            if (sqrtf(lengthSq(velocity)) < 1.0f) {
                dead = 1;
            } else {
                if (floor - pos.z > 18.0f) {
                    velocity.x = -velocity.x;
                    velocity.y = -velocity.y;
                }
                pos.z = floor;
                hit = 1;
                bounce();
            }
        }
        if (!(frameNm & 7)) {
            Point3 lo(pos.x - radius, pos.y - radius, pos.z - radius);
            Point3 hi(pos.x + radius, pos.y + radius, pos.z + radius);
            GameObject *list[64];
            objectFindInBox(lo, hi, list, 0x40);
            item::description d;
            setAttribute(&d, 21, 1, 1, 0);
            for (int i = 0; list[i]; i++) {
                GameObject *o = list[i];
                if (o != this)
                    gameAttackResolver(o, this, 1.0f, 1.0f, 100000, 0, 0, 0x100C040, &d, false);
            }
        }
    }
    if (pos.z < lowestZ)
        dead = 1;
    if (dead) {
        objectAddToDeleteList(this);
    } else {
        fxFlyingFire(&pos, &velocity, (unsigned char)c28, 0.25f, false);
        if (hit)
            tumbleSpeed = (short)tumbleSpeed / 2;
    }
}

void floorAdd(Point3 pos, short heading, float size, int a, int b);

// The first bounce plays the hit sound; each one slows it down (a lit one more so). When it turns back up off the floor it leaves a scorch
// mark now and then (at most three per thrower, counted in the thrower's first byte), and a lit one (leavesFire) sheds a fire like its Jr.
void FireBomblet::bounce()
{
    Point3 at;
    if (!bounces)
        soundPlaySequence((AnimationHeader *)lumpFindResource("firebomb.lmp", "catapult_fireball_hit.anm"), this, 1.0f);
    bounces++;
    if (thrown)
        velocity *= 0.33f;
    else
        velocity *= 0.5f;
    if (velocity.z < 0.0f) {
        velocity.z = -velocity.z;
        if (bounces != 1 && scorchCount && *(signed char *)scorchCount < 3 && (syncRand() & 3) == 0) {
            Point3 p(pos.x, pos.y, floorZ + 1.0f);
            floorAdd(p, syncRand(), 24.0f, 9, 0);
            (*(unsigned char *)scorchCount)++;
        }
    }
    at.z = floorZ;
    if (leavesFire) {
        if (cutMode || frameNm % 37 == 0) {
            at.x = pos.x + ((syncRand() * 0.0000152587890625f - 0.5f) * (syncRand() * 0.0000152587890625f * 40.0f + 10.0f));
            at.y = pos.y + ((syncRand() * 0.0000152587890625f - 0.5f) * (syncRand() * 0.0000152587890625f * 40.0f + 10.0f));
            new (blockAlloc(sizeof(StaticFire))) StaticFire(at, 240.0f, (unsigned)syncRand() % 10 * 60 + 240, 0.5f);
        }
    }
}

// The particles of the unit.
#include "particle.h"
extern ParticleDef sparkParticle asm("sparkParticle_008D62D0");
ParticleDef sparkParticle(295, 195, 111, 149, 226, 11, 14, 24, 4.0f, 6.0f, -3.3f, 2, 1, 0, 0);
