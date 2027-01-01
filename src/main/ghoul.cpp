// Unit main/Ghoul.
#include "monsters.h"
#include "gameobject.h"

extern GameObject::resourceMap ghoulResourceMap[];
extern GameObject::resourceMap ghoulBlueResourceMap[];
void objectAddToSlowRunList(GameObject *o);
void animRandomizeTime(AnimationState *a);

Ghoul::Ghoul(Point3 pos, short heading, int blue, char **tags)
    : Creature(pos, heading, blue ? ghoulBlueResourceMap : ghoulResourceMap,
               (float)(int)((eRand() & 7) + ((eRand() & 7) + (eRand() & 7)) + 0x12), tags)
{
    moveSpeed = 170.0f;
    turnSpeed = 0.7f;
    radius = 18.0f;
    resist[4] = 0.3f;
    resist[3] = 1.0f;
    resist[2] = 1.0f;
    createdFrame = frameNm;
    species = 0x10;
    flags64 |= 0x8000LL << 18;
    active = 0;
    state = 0;
    setParameters(1.3f, 1.0f, 1.0f, 1.0f, 1.0f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[21].anim, 1);
    animRandomizeTime(&animation);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.2f, 2, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.2f, 2, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.2f, 2, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.2f, 2, 0.4f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x11, 0.1f, 1, 0.4f, 2, 0.425f, 4, 0.0f, 0);
    setAnimEventFlags(0x12, 0.1f, 1, 0.4f, 2, 0.425f, 4, 0.0f, 0);
    setAnimEventFlags(0x13, 0.1f, 1, 0.4f, 2, 0.425f, 4, 0.0f, 0);
    setAnimEventFlags(0x14, 0.1f, 1, 0.4f, 2, 0.425f, 4, 0.0f, 0);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    finishConstruction();
}

// The chunk of the model that the lost parts (mask) leave behind.
static inline GutChunk *makeChunk(Ghoul *g, long long mask)
{
    GutChunk *chunk = (GutChunk *)blockAlloc(0x268);
    if (chunk)
        new (chunk) GutChunk(g->pos, g->heading, (_modelHeader *)g->resources[1].anim, &g->animation,
                             (char *)g->resources[0].id, (char *)g->resources[1].id, (char *)g->resources[2].id, mask, 7, 0,
                             1.0f);
    return chunk;
}

// Marks body part `part` as lost and throws it off as a chunk, hopping up.
void Ghoul::loseBodyPart(int part)
{
    long long mask = 0;
    switch (part) {
    case 0:
        mask = 8;
        chunkSet |= 2;
        break;
    case 1:
        mask = 0x10;
        chunkSet |= 4;
        break;
    case 2:
        mask = 0x20;
        chunkSet |= 8;
        break;
    case 3:
        mask = 0x40;
        chunkSet |= 0x10;
        break;
    case 4:
        mask = 2;
        chunkSet |= 1;
        break;
    }
    GutChunk *chunk = makeChunk(this, mask);
    if (chunk)
        chunk->body.vel.z += 2.0f;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
}

// A Ghoul calling an alert (kind 0) gets the others still idle or wandering (state 0 or 1) going to where.
void Ghoul::msg_alert(int kind, float radius, Point3 where, GameObject *who)
{
    if (kind == 0 && who && typeid(*who) == typeid(Ghoul) && (unsigned short)state < 2) {
        setState(13);
        wanderTarget = where;
    }
}

void animGlobalSync(AnimationState *a);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);

// Starts the animation (and the movement speed and timers) of the new state.
void Ghoul::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x5A + 0x5A;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[22].anim, 0.3f, 3);
        break;
    case 1:
        moveSpeed = 170.0f;
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 13:
        moveSpeed = 170.0f;
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 3:
        moveSpeed = 170.0f;
        if (state != 3)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 16: {
        moveSpeed = 200.0f;
        f3C8 = 0;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        f3C4 = findClearPath(pos, heading, eRand() & 1, 3.0f);
        short d = f3C4 - heading;
        int dir;
        if (d < -0x2000 && d > -0x6000)
            dir = 0x14;
        else if (d < 0x2000)
            dir = 0x12;
        else if (d >= 0x2000 && d < 0x6000)
            dir = 0x13;
        else
            dir = 0x11;
        if (dir == 0x11)
            moveSpeed = 250.0f;
        animAddOneShot(&animation, (AnimationHeader *)resources[dir].anim, 0.01f, 0.1f, 8);
        break;
    }
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[24].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 0xF0 + 0xF0;
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        break;
    case 6: {
        float t = 0.1f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[3 + (eRand() & 1)].anim, t, t, 8);
        break;
    }
    case 17: {
        float t = 0.1f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, t, t, 8);
        f100 = 0x14;
        break;
    }
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[22].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9) {
            newState = 9;
        } else if (state == 6 && (animation.status & 8)) {
            newState = 6;
        } else if (state == 0x11 && (animation.status & 8)) {
            newState = 0x11;
        } else if (state == 0xF) {
            newState = 0xF;
        } else if (eRand() % 3 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[27].anim, 1.0f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0.1f, 0x14);
            f3C0 = stunStart + eRand() % 0xB4 + 0x78;
            newState = 0xF;
        } else {
            animAddOneShot(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 0.1f, 0x10);
        }
        break;
    case 10:
        if (!(flags & 2))
            flags &= ~1;
        c28 = 0x3C;
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.4f, 0.25f, "ghoulflesh");
        if (flags & 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.3f, 6);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.3f, 0xE);
        death();
        break;
    }
    if (newState == 0xF)
        flags |= 1;
    else if (state == 0xF && newState != state)
        flags &= ~1;
    state = newState;
}

void floorAdd(Point3 pos, short heading, float size, int a, int b);

// (msg_run is in ghoulrun.cpp)
