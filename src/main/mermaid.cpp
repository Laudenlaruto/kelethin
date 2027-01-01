// Mermaid (main/Mermaid).
#include "monsters.h"

extern GameObject::resourceMap mermaidResourceMap[];
void objectAddToSlowRunList(GameObject *o);

// speedScale goes after the other stores, just before setParameters: first, GCC numbered the 1.0 register ahead of 1.2.
Mermaid::Mermaid(Point3 pos, short heading, char **tags) : Creature(pos, heading, mermaidResourceMap, 10.0f, tags)
{
    c28 = 50;
    c29 = 50;
    radius = 25.0f;
    turnSpeed = 1.2f;
    createdFrame = frameNm;
    flags64 |= 0x200040000LL;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f100 = 0;
    speedScale = 1.0f;
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[11].anim, 1);
    objectAddToSlowRunList(this);
    finishConstruction();
}

void Mermaid::msg_draw()
{
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
}

void objectRemoveFromRunList(GameObject *o);

void Mermaid::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    creatureAdvanceAnimation(1.0f);
    slideBack(0.2f);
    updateEnemy();
    move2(Point3(0.0f, 0.0f, 0.0f));
    switch (state) {
    case 0:
        if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (f100 < stunStart)
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first)
            setState(0);
        break;
    case 5:
        if (bExitStatePersueIdle())
            setState(3);
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(0);
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);

void Mermaid::setState(int newState)
{
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 0x78 + 300;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.3f, 0x803);
        break;
    case 5:
    case 8:
        animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0.1f, 0x10);
        break;
    case 10:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.3f, 6);
        break;
    }
    state = newState;
}
