// FireBeetle, FireFly and beetleProjectile (main/FireBeetle).
#include "../ptrint.h"
#include "gameobject.h"
#include "monsters.h"
#include "lightset.h"
#include "attribute.h"
#include "vec.h"
#include "insphere.h"

void beetleProjectile::msg_collision(GameObject *other)
{
    if (typeid(*other) == typeid(FireBeetle))
        return;
    MissileWeapon::msg_collision(other);
}

extern _texture *haloTexture4;

// Hovers the beetle model on a bobbing path, draws a glow sprite at each wing and restores the position.
void FireFly::msg_draw()
{
    Point3 *pp = &pos;
    Point3 saved = *pp;
    pp->x += icos(stunStart * 1000) * 10.0f;
    pos.y += isin(stunStart * 1000) * 10.0f;
    pos.z += icos(stunStart * 1000) * 10.0f + 20.0f;
    {
        Point3 a;
        Point3 *ap = &a;
        float ax = icos(heading) * -5.0f;
        float ay = isin(heading) * -5.0f;
        ap->x = ax;
        ap->z = 30.0f;
        ap->y = ay;
        pp->x += ap->x;
        pp->y += ap->y;
        pp->z += ap->z;
    }
    P_FaceSprite(*pp, 5.0f, isin(frameNm << 14) * 1000.0f + 16067.0f, 250, 150, 0, 40, haloTexture4, 0, 2);
    {
        Point3 b;
        Point3 *bp = &b;
        float bx = icos(heading) * -5.0f;
        float by = isin(heading) * -5.0f;
        bp->x = bx;
        bp->z = 30.0f;
        bp->y = by;
        pp->x -= bp->x;
        pp->y -= bp->y;
        pp->z -= bp->z;
    }
    ((FireBeetle *)this)->FireBeetle::msg_draw();
    *pp = saved;
}

// The chunk of the model that the lost part (drawFlags) leaves behind.
static inline GutChunk *makeChunk(Creature *s, long drawFlags)
{
    GutChunk *chunk = (GutChunk *)blockAlloc(0x268);
    if (chunk)
        new (chunk) GutChunk(s->pos, s->heading, (_modelHeader *)s->resources[1].anim, &s->animation,
                             (char *)s->resources[0].id, (char *)s->resources[1].id, (char *)s->resources[2].id, drawFlags, 7, 2,
                             1.0f);
    return chunk;
}

// Marks body part `part` (2 to 7) as lost and throws it off as a gut chunk, hopping up.
void FireBeetle::loseBodyPart(int part)
{
    long drawFlags = 0;
    switch (part) {
    case 2:
        chunkSet |= 2;
        drawFlags = 4;
        break;
    case 3:
        chunkSet |= 4;
        drawFlags = 6;
        break;
    case 4:
        chunkSet |= 8;
        drawFlags = 0x40;
        break;
    case 5:
        chunkSet |= 0x10;
        drawFlags = 0xC00;
        break;
    case 6:
        chunkSet |= 0x20;
        drawFlags = 0x80;
        break;
    case 7:
        chunkSet |= 0x40;
        drawFlags = 0x300;
        break;
    }
    GutChunk *chunk = makeChunk(this, drawFlags);
    if (chunk)
        chunk->body.vel.z += 2.0f;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
}

// A fireball of the beetle: a missile weapon with no model or sounds, linked to its owner; f1C8 keeps its animation.
beetleProjectile::beetleProjectile(Point3 at, Point3 dir, int h, Creature *owner, int a, int b, int c, int d, int e,
                                   AnimationHeader *hdr)
    : MissileWeapon(0, 0, 0, at, dir, h, owner, 0, 0, a, b, c, d, e, 4, 0)
{
    if (owner)
        listOnewayLink(&f1C4, LINKS(owner), owner);
    f1C8 = hdr;
}

// While it is in state 13 everything it touches that is not another beetle of its kind is hurt by 4 to 11; once it has
// touched something that cannot take part in the fight (flag 4 clear) and still has enemies, it is deleted. Otherwise the
// common handling.
void FireBeetle::msg_moveCollision(GameObject **others)
{
    if (state == 13) {
        int ok = 1;
        int i = 0;
        if (*(int *)others) {
            do {
                if (typeid(*others[i]) != typeid(*this)) {
                    if (!(others[i]->flags & 4))
                        ok = 0;
                    others[i]->msg_hurt((float)(int)((eRand() & 7) + 4), this, 0x40001);
                }
                i++;
            } while (others[i]);
        }
        if (enemies.first && !ok)
            setState(3);
    } else {
        Creature::msg_moveCollision(others);
    }
}

void animRandomizeTime(AnimationState *a);
void objectAddToSlowRunList(GameObject *o);

// 49/123 aligned, 0x1ec vs 0x1e4: our frame is 16 bytes larger (an extra saved register and Point3 temporary), so the whole
// prologue and the order of the light stores are off. In the NONMATCHING build FireFly derives from FireBeetle (retail calls
// its constructor); the build-visible class stays on Creature.
// A FireBeetle body that flies: a firefly carries a small light (at 0x428, filled in by hand rather than constructed).
FireFly::FireFly(Point3 at, short h, char **tags) : FireBeetle(at, h, tags, 0), light(at, 200, 150, 50, 0, 120.0f, 1.0f)
{
    setParameters(2.3f, 1.0f, 2.0f, 1.0f, 1.0f, 1);
    moveSpeed = 160.0f;
    turnSpeed = 20.0f;
    radius = 12.0f;
    state = 1;
    createdFrame = frameNm;
    species = 0x12;
    flags64 |= 0x101000;
    f100 = 0x168;
    speedScale = 0.5f;
    active = 0;
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[8].anim, 1);
    animRandomizeTime(&animation);
    objectAddToSlowRunList(this);
    light.worldCol[0] = 0x33;
    light.worldCol[3] = 0;
    light.worldCol[1] = 0x27;
    light.worldCol[2] = 0x12;
    finishConstruction();
}

// Wobbles while charging (state 13); in state 14 glows for about a second, and the ambient light follows its own offset.
void FireBeetle::msg_draw()
{
    Point3 *pp = &pos;
    Point3 saved = *pp;
    if (state == 13) {
        pp->x += icos(stunStart * 1500) * 3.0f;
        pos.y += isin(stunStart * 1500) * 3.0f;
        pos.z += icos(stunStart * 1500) * 5.0f;
    }
    if (state == 14) {
        short c0[4] = {0xFA, 0xDD, 0x3D, 0x60};
        short c1[4] = {0x96, 0x84, 0x25, 0x17};
        int t = frameNm - createdFrame;
        if (t < 16)
            fxRunCreatureGlow(this, (_modelHeader *)resources[1].anim, &animation, *pp, heading, &fx, 0.0f, 1.0f, 0.0f, c0,
                              c1, 0, 0.25f, -2000);
        else if (t >= 41)
            fxRunCreatureGlow(this, (_modelHeader *)resources[1].anim, &animation, *pp, heading, &fx, 0.0f, 1.0f, 0.0f, c0,
                              c1, 2, 0.25f, -2000);
        else
            fxRunCreatureGlow(this, (_modelHeader *)resources[1].anim, &animation, *pp, heading, &fx, 0.0f, 1.0f, 0.0f, c0,
                              c1, 1, 1.0f, -2000);
        short amb[4];
        for (int j = 0; j < 4; j++)
            amb[j] = (int)ambientOffset[j];
        lightSetAmbientOffset(amb);
    }
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    lightResetOptionalParams();
    *pp = saved;
}

extern ParticleDef fuseParticle asm("fuseParticle_007D72B0");
extern ParticleDef smokeParticle asm("smokeParticle_007D7300");
void floorAdd(Point3 pos, short heading, float size, int a, int b);

// Sparks and smoke trail behind the fireball, which falls (gravity 8.9999991f on z) and moves; once it has hit something
// (frame past f_EC) it plays its sound, scatters five loose fires and scorch marks around it and deletes itself.
void beetleProjectile::msg_run()
{
    Point3 v;
    for (int n = 0; n < 2; n++) {
        inSphere(this, &v);
        if (v.z < 0.0f)
            v.z = -v.z;
        v *= 5.0f;
        v.z *= 5.0f;
        P_AddParticle(&fuseParticle, &pos, &v, 0.0f);
    }
    inSphere(this, &v);
    if (v.z < 0.0f)
        v.z = -v.z;
    v *= 1.28f;
    v.z *= 24.72f;
    P_AddParticle(&smokeParticle, &pos, &v, 0.0f);
    velocity.z -= 8.9999991f;
    if (move(velocity))
        endFrame = 0;
    if (frameNm >= endFrame) {
        soundPlaySequence(f1C8, this, 1.0f);
        for (int n = 0; n < 5; n++) {
            Point3 pt;
            inSphere(this, &pt);
            pt *= 20.0f;
            pt += pos;
            pt.z = worldFindHeight(world, pos, 6.0f) + 1.0f;
            if (f1C4.first) {
                void *mem = blockAlloc(0x54);
                if (mem)
                    new (mem) LooseFire(pt, (GameObject *)f1C4.first->object);
            }
            Point3 q = Point3(pt.x, pt.y, pt.z + 1.0f);
            floorAdd(q, eRand(), 24.0f, 9, 0);
        }
        delete this;
    }
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animSetToEnd(AnimationState *a);

// The beetle's states: 0 idle, 1 wander, 3 walk, 5 and 9 transitions, 6 and 14 pauses, 8 hurt, 10 dying (may lose a body
// part and drops treasure), 13 charge.
void FireBeetle::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 60 + 0x78;
        animAddTransitionTo(&animation,(AnimationHeader *)resources[10].anim, 0.5f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        if (state == 13) {
            flags64 &= ~0x100000LL;
            animAddTransitionTo(&animation,(AnimationHeader *)resources[15].anim, 1.0f, 3);
            animAddOneShot(&animation,(AnimationHeader *)resources[13].anim, 0.01f, 0.1f, 8);
        } else {
            animAddTransitionTo(&animation,(AnimationHeader *)resources[15].anim, 0.1f, 3);
        }
        moveSpeed = 160.0f;
        break;
    case 3:
        moveSpeed = 160.0f;
        if (state == 13) {
            flags64 &= ~0x100000LL;
            animAddTransitionTo(&animation,(AnimationHeader *)resources[15].anim, 1.0f, 3);
            animAddOneShot(&animation,(AnimationHeader *)resources[13].anim, 0.01f, 0.1f, 8);
        } else if (state != 3) {
            animAddTransitionTo(&animation,(AnimationHeader *)resources[15].anim, 0.1f, 3);
        }
        break;
    case 5:
        animAddTransitionTo(&animation,(AnimationHeader *)resources[12].anim, 0.1f, 3);
        break;
    case 13:
        moveSpeed = 180.0f;
        flags64 |= 0x100000LL;
        f3C0 = stunStart + 0x78;
        animAddTransitionTo(&animation,(AnimationHeader *)resources[8].anim, 2.0f, 3);
        animAddOneShot(&animation,(AnimationHeader *)resources[14].anim, 0.01f, 0.1f, 8);
        break;
    case 6:
        animAddTransitionTo(&animation,(AnimationHeader *)resources[12].anim, 0.1f, 3);
        animAddOneShot(&animation,(AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
        f100 = eRand() % 20 + 20;
        break;
    case 14:
        animAddTransitionTo(&animation,(AnimationHeader *)resources[12].anim, 0.1f, 3);
        animAddOneShot(&animation,(AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
        f100 = eRand() % 20 + 20;
        f3C4 = stunStart + 0x12C;
        break;
    case 9:
        animAddTransitionTo(&animation,(AnimationHeader *)resources[10].anim, 0.5f, 3);
        break;
    case 8:
        if (state == 9 || (state == 6 && (animation.status & 8))) {
            newState = state;
        } else if (state == 13) {
            f100 = stunStart + eRand() % 60 + 0x78;
            animAddTransitionTo(&animation,(AnimationHeader *)resources[10].anim, 2.0f, 3);
            animAddOneShot(&animation,(AnimationHeader *)resources[13].anim, 0.01f, 0.1f, 8);
            newState = 0;
        } else if (state != 8) {
            animAddOneShot(&animation,(AnimationHeader *)resources[9].anim, 0.1f, 0.1f, 0x10);
        }
        break;
    case 10:
        if (eRand() % 3 == 0) {
            int part = eRand() % 6 + 2;
            if (part == 5)
                part = 4;
            else if (part == 7)
                part = 6;
            loseBodyPart(part);
        }
        dropTreasure(pos, heading, 36.0f, 2.0f, 2.8f, 0.0f, 1.0f, 0.25f, "fire_beetle_eye");
        animAddTransitionTo(&animation,(AnimationHeader *)resources[4 + (eRand() & 3)].anim, 0.1f, 6);
        if (flags & 2)
            animSetToEnd(&animation);
        death();
        break;
    }
    state = newState;
}

// (msg_run is in firebeetlerun.cpp)
