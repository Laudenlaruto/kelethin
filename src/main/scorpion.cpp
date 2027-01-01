// Unit main/Scorpion.
#include "monsters.h"
#include "gameobject.h"
#include "attribute.h"

// The chunk of the model that the lost parts (mask) leave behind.
static inline GutChunk *makeChunk(Scorpion *s, long long mask)
{
    GutChunk *chunk = (GutChunk *)blockAlloc(0x268);
    if (chunk)
        new (chunk) GutChunk(s->pos, s->heading, (_modelHeader *)s->resources[1].anim, &s->animation,
                             (char *)s->resources[0].id, (char *)s->resources[1].id, (char *)s->resources[2].id, mask, 14, 2,
                             1.0f);
    return chunk;
}

// Marks body part `part` as lost and throws what was showing of it off as a chunk, hopping up.
void Scorpion::loseBodyPart(int part)
{
    long long before = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    chunkSet |= 1 << part;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    before &= ~activeChunks;
    GutChunk *chunk = makeChunk(this, before);
    if (chunk)
        chunk->body.vel.z += 2.0f;
}

extern GameObject::resourceMap scorpionResourceMap[];
void objectAddToSlowRunList(GameObject *o);

Scorpion::Scorpion(Point3 pos, short h, char **tags) : Creature(pos, h, scorpionResourceMap, 10.0f, tags)
{
    c28 = 0x46;
    radius = 30.0f;
    createdFrame = frameNm;
    turnSpeed = 1.2f;
    species = 0x12;
    flags64 |= 0x8000001000LL;
    fD8 = 1;
    moveSpeed = 0;
    damageTaken = 0;
    active = 0;
    state = 0;
    float ev = 0.3f;
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    float half = 0.5f;
    float weight = 0.4f;
    chunkSet = 0;
    resist[2] = weight;
    speedScale = (float)((int)(eRand() % 6) * 0.05f + 0.75);
    radius *= speedScale;
    variant = eRand() & 1;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[16].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(5, ev, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, ev, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(7, ev, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, ev, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xB, half, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xC, half, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);

void Scorpion::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x3C + 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.3f, 0x803);
        break;
    case 3:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.3f, 0x803);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.1f, 3);
        break;
    case 6: {
        float t = 0.1f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, t, 3);
        if (eRand() % 6 != 0) {
            animAddOneShot(&animation, (AnimationHeader *)resources[5 + eRand() % 3].anim, t, t, 8);
        } else {
            newState = 0xD;
            animAddOneShot(&animation, (AnimationHeader *)resources[8].anim, t, t, 8);
        }
        f100 = eRand() % 0x14;
        break;
    }
    case 14: {
        float t = 0.1f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, t, t, 0x808);
        break;
    }
    case 15: {
        float t = 0.1f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, t, t, 0x808);
        break;
    }
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9 || (state == 6 && (animation.status & 8)))
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0.1f, 0x10);
        break;
    case 10:
        if (eRand() % 3 == 0)
            loseBodyPart(eRand() % 6);
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.4f, 0.25f, "poisongland");
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11 + (eRand() & 1)].anim, 0.3f, 0x806);
        death();
        break;
    }
    state = newState;
}

extern int gameDifficulty;
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void objectRemoveFromRunList(GameObject *o);

// Each frame: looks for an enemy, closes in and picks an attack, by its state.
void Scorpion::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.5f);
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF) || enemyInZone(500.0f, 0x3E80))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first)
            setState(0);
        else if (enemyInZone(radius + 20.0f, 0x1770))
            setState(6);
        else if (enemyInZone(radius + 20.0f, 0x7FFF))
            turnToFaceEnemy();
        else
            steerAndRouteToEnemy();
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 0x1770))
            setState(6);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
    case 13:
        if (enemies.first) {
            if (adv & 1) {
                if (state == 0xD) {
                    item::description d;
                    if (gameDifficulty == 2) {
                        statA /= 4;
                        statB /= 4;
                    } else if (gameDifficulty == 3) {
                        statA /= 8;
                        statB /= 8;
                    }
                    setAttribute(&d, 0x17, statA, statB, 0);
                    produceMeleeDamage(36.0f, statA, statB, statC, 0x10004, &d);
                } else {
                    produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
                }
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0) {
            unsigned r = eRand();
            if (r & 1)
                setState(14);
            else if (r & 2)
                setState(15);
            else
                setState(3);
        }
        break;
    case 14:
    case 15:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (!(animation.status & 8))
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(0);
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        if (adv & 1) {
            if (flags & 2)
                return;
            Point3 p;
            p.x = pos.x + icos(heading);
            p.y = pos.y + isin(heading);
            p.z = pos.z;
            short ang = eRand();
            floorAdd(p, ang, (float)(int)(eRand() % 10 + 25), 6, 1);
        }
        break;
    }
}
