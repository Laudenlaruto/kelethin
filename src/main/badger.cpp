// Unit main/Badger.
#include "monsters.h"

extern GameObject::resourceMap badgerResourceMap[][22];
extern char levelName[];
extern "C" int strcmp(const char *a, const char *b);
void animAdd(AnimationState *a, AnimationHeader *h, int mode);
void animInitState(AnimationState *a);
void objectAddToSlowRunList(GameObject *o);

void floorAdd(Point3 pos, short heading, float size, int a, int b);

// Each frame: states 0 and 1 watch for enemies (0 goes on the hunt, 1 goes back to idle), 3 closes in on an enemy and
// picks one of the attacks (6, 14, 15, 16) by where it stands, 5 waits to bite, 6 and 13..16 are the attacks (the damage
// is produced once, when the animation says so), 8 and 9 wait for their animation or timer, 10 (dying) leaves a splash.
void Badger::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.2f);
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x3E80))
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
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone2(0.0f, 60.0f, heading, 3000, 0.0f, 0)) {
            unsigned short r = eRand() % 5;
            if (r == 0)
                setState(14);
            else if (r == 1)
                setState(15);
            else
                setState(6);
        } else if (enemyInZone2(radius + 25.0f, 100.0f, heading, 3000, 0.0f, 0)) {
            setState(16);
        } else if (enemyInZone2(0.0f, 60.0f, heading + 8000, 3000, 0.0f, 0)) {
            setState(14);
        } else if (enemyInZone2(0.0f, 60.0f, heading - 8000, 3000, 0.0f, 0)) {
            setState(15);
        } else if (alternateEnemyInZone(0.0f, radius + 25.0f, heading, 3000)) {
            unsigned short r = eRand() % 5;
            if (r == 0)
                setState(14);
            else if (r == 1)
                setState(15);
            else
                setState(6);
        } else if (alternateEnemyInZone(0.0f, radius + 25.0f, heading + 8000, 3000)) {
            setState(14);
        } else if (alternateEnemyInZone(0.0f, radius + 25.0f, heading - 8000, 3000)) {
            setState(15);
        } else if (enemyInZone(radius + 20.0f, 0x7FFF)) {
            turnToFaceEnemy();
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemies.first) {
            if (enemyInZone2(0.0f, radius + 25.0f, heading, 3000, 0.0f, 0))
                setState(6);
            else if (alternateEnemyInZone(0.0f, radius + 25.0f, heading, 3000))
                setState(6);
            else if (bExitStatePersueIdle())
                setState(3);
        } else if (bExitStatePersueIdle()) {
            setState(3);
        }
        break;
    case 6:
    case 13:
    case 14:
    case 15:
    case 16: {
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (adv & 1) {
            int kind = 8;
            if (variant != 1 && (state == 6 || state == 16 || state == 13))
                kind |= eRand() % 3 == 0 ? 0x80000 : 0x40000;
            produceGeneralDamage(0.0f, radius + 25.0f, heading, 3000, statA, statB, statC, kind, 0);
            f3C0 = 1;
        }
        if (enemies.first) {
            if (state == 6 && !f3C0 && (animation.status & 8) && enemyInZone(radius + 10.0f, 3000))
                turnToFaceEnemy();
            if (state == 16 && (animation.status & 8) && enemyInZone(radius + 10.0f, 3000))
                turnToFaceEnemy();
            if (state == 13 && (animation.status & 8) && enemyInZone(radius + 10.0f, 3000))
                turnToFaceEnemy();
        }
        if ((adv & 2) && state != 6 && enemyInZone2(0.0f, 60.0f, heading, 3000, 0.0f, 0))
            setState(6);
        if (!(animation.status & 8))
            setState(3);
        break;
    }
    case 8:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80)
            objectAddToSlowRunList(this);
        if (adv & 4)
            flags |= 1;
        if (adv & 1) {
            Point3 p = pos;
            short ang = eRand();
            floorAdd(p, ang, (float)(int)(eRand() % 10 + 35), 0, 1);
        }
        break;
    }
}

// A badger of the given variant (1: the small kind, which is faster and turns quicker; the other is bigger, and its speed
// depends on the level "faydark1"). It starts in state 0 with the animation 16 and has the animation event flags of its steps.
Badger::Badger(Point3 pos, short heading, char **tags, int variant) : Creature(pos, heading, badgerResourceMap[variant], 10.0f, tags)
{
    c28 = 0x28;
    moveSpeed = 0.0f;
    turnSpeed = 1.0f;
    radius = 35.0f;
    createdFrame = frameNm;
    species = 3;
    flags64 |= 0x200000000LL;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    this->variant = variant;
    if (this->variant == 1) {
        resist[1] = 1.0f;
        resist[0] = -0.3f;
        speedScale = 0.8f;
        bodyOffset = -10.0f;
        radius = 25.0f;
        setParameters(6.0f, 3.2f, 3.0f, 1.8f, 2.0f, 1);
    } else {
        c28 = 0x2D;
        bodyOffset = -15.0f;
        if (!strcmp(levelName + 0x51, "faydark1"))
            setParameters(20.0f, 4.6f, 3.0f, 3.0f, 4.5f, 1);
        else
            setParameters(10.0f, 4.2f, 2.5f, 1.8f, 2.0f, 1);
    }
    chunkSet = 0;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[16].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(4, 0.3f, 1, 0.8f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.3f, 1, 0.8f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.3f, 1, 0.8f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(7, 0.3f, 1, 0.8f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(10, 0.5f, 1, 0.9f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(11, 1.0f, 5, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(12, 1.0f, 5, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// The badger's states: 0 idle, 1 and 7 wander / pause (both end with an animation sync), 3 walk, 5 and 9 the same idle
// transition, 6 and 13..16 one-shot animations (clearing f3C0), 8 a one-shot that waits for the current one (states 6 and 9),
// 10 dying (drops treasure, plays one of two death animations, then calls death). Other states are taken as they are.
void Badger::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
        f100 = stunStart + 0xB4;
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 7:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 0x803);
        f100 = stunStart + 0x3C;
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (state != 3 && state != 6 && state != 14 && state != 15 && state != 16 && state != 13)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.2f, 0x803);
        animGlobalSync(&animation);
        break;
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.1f, 0.1f, 0x808);
        f3C0 = 0;
        break;
    case 14:
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 0x4808);
        f3C0 = 0;
        break;
    case 15:
        animAddOneShot(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0.1f, 0x4808);
        f3C0 = 0;
        break;
    case 16:
        animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0.1f, 0x808);
        f3C0 = 0;
        break;
    case 13:
        animAddOneShot(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0.1f, 0x808);
        f3C0 = 0;
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0.1f, 0x10);
        break;
    case 5:
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
        break;
    case 10:
        if (!(flags & 2))
            flags &= ~1;
        dropTreasure(pos, heading, 36.0f, 2.0f, 2.8f, 0.0f, 3.0f, 0.25f, 0);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11 + (eRand() & 1)].anim, 0.1f, 6);
        death();
        break;
    }
    state = newState;
}

// Draws the badger, with its second texture (the hurt one) once it is down to a quarter of its hit points.
void Badger::msg_draw()
{
    if (hitPoints < maxHitPoints * 0.25f)
        draw((_modelHeader *)resources[1].anim, (_texture *)resources[3].anim, 0);
    else
        draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
}
