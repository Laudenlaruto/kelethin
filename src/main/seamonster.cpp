// SeaMonster (main/SeaMonster).
#include "monsters.h"

extern "C" int sprintf(char *, const char *, ...);
extern char minibossName[] asm("buffer.1056_007D6DD0");

extern GameObject::resourceMap seamonsterResourceMap[];
void objectAddToSlowRunList(GameObject *o);

// speedScale is stored last, before setParameters (as in Mermaid::Mermaid): the 1.0 register is then numbered after 1.2.
SeaMonster::SeaMonster(Point3 pos, short heading, char **tags) : Creature(pos, heading, seamonsterResourceMap, 10.0f, tags)
{
    c28 = 0x41;
    c29 = 0x32;
    turnSpeed = 1.2f;
    radius = 35.0f;
    createdFrame = frameNm;
    flags64 |= 0x8000040000LL;
    bodyOffset = 10.0f;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f100 = 0;
    f3C0 = 0;
    speedScale = 1.0f;
    setParameters(9.0f, turnSpeed, 2.0f, speedScale, speedScale, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[7].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(4, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
    if ((int)(flags64 & 1)) {
        flags64 |= 0x20000000;
        speedScale = 1.15f;
        radius += 5.0f;
    }
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// The sea monster's states: 0 idle, 1 and 3 wander / swim (both end with an animation sync), 5 and 9 idle transitions,
// 6, 13, 14 and 15 one-shot animations that also set the next action frame, 8 a one-shot that waits for the current one
// (states 6 and 9), 10 dying (drops treasure, plays its death animation, then calls death). Other states are taken as they are.
void SeaMonster::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 0x78 + 0x12C;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 3);
        break;
    case 13:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0.1f, 0x808);
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0.1f, 0x808);
        break;
    case 6:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[5 + (eRand() & 1)].anim, 0.5f, 0.5f, 8);
        f100 = eRand() % 0xC;
        break;
    case 15:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.5f, 0.5f, 8);
        f100 = eRand() % 0x14;
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0.1f, 0x10);
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        break;
    case 10:
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.8f, 0.6f, 2.0f, 0.25f, 0);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.3f, 6);
        death();
        break;
    }
    state = newState;
}

void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);
void objectRemoveFromRunList(GameObject *o);

void SeaMonster::msg_run()
{
    char buf[32];
    if (active && !f3C0 && (int)(flags64 & 1)) {
        soundResetStream(0);
        sprintf(buf, "mx_boss_generic%d_l.vag", (eRand() & 3) + 1);
        soundStartMusic(buf, 0x103);
        f3C0 = 1;
    }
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
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (f100 < stunStart)
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first)
            setState(0);
        else if (enemyInZone(radius + 20.0f, 5000))
            setState(6);
        else if (enemyInZone(radius + 60.0f, 5000))
            setState(15);
        else if (enemyInZone(radius + 60.0f, 0x7FFF))
            turnToFaceEnemy();
        else
            steerAndRouteToEnemy();
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 5000))
            setState(6);
        else if (enemyInZone(radius + 60.0f, 5000))
            setState(15);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 13:
    case 14:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (!(animation.status & 8))
            setState(3);
        break;
    case 6:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first && (adv & 1))
            produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 15:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first && (adv & 1))
            produceMeleeDamage(60.0f, statA, statB, statC, 8, 0);
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(0);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}

void SeaMonster::msg_draw()
{
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
}

const char *SeaMonster::getMinibossName()
{
    sprintf(minibossName, "MBSeaMonster%d", miniboss);
    return minibossName;
}
