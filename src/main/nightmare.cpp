// Nightmare (main/Nightmare).
#include "monsters.h"

extern GameObject::resourceMap nightmareResourceMap[];
void objectAddToSlowRunList(GameObject *o);

Nightmare::Nightmare(Point3 pos, short heading, char **tags) : Creature(pos, heading, nightmareResourceMap, 10.0f, tags)
{
    c28 = 25;
    radius = 25.0f;
    speedScale = 1.2f;
    createdFrame = frameNm;
    flags64 |= 0x200040000LL;
    moveSpeed = 0.0f;
    turnSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f100 = 0;
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[3].anim, 1);
    objectAddToSlowRunList(this);
    finishConstruction();
}

void Nightmare::msg_draw()
{
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
}

void animInc(AnimationState *a, AnimationHeader *h, float f);
void animRemove(AnimationState *a, AnimationHeader *h, float f);

int Nightmare::turnToFace(int what, Point3 target)
{
    int ang = iatan2(target.y - pos.y, target.x - pos.x);
    if (what == 1)
        ang += 0x8000;
    short diff = ang - (unsigned short)heading;
    if (diff > 1000) {
        animComponent *c = animGetAnimComponent(&animation, (AnimationHeader *)resources[8].anim);
        if (state == 3 || state == 1) {
            if (!c)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.25f, 0x4801);
            else
                animInc(&animation, (AnimationHeader *)resources[8].anim, 0.5f);
        }
    } else {
        animRemove(&animation, (AnimationHeader *)resources[8].anim, 0.5f);
    }
    return diff;
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animRemove(AnimationState *a, AnimationHeader *h, float f);
void animGlobalSync(AnimationState *a);

void Nightmare::setState(int newState)
{
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 0x78 + 300;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 0x803);
        animGlobalSync(&animation);
        if (f3C0.first)
            ((Creature *)f3C0.first->object)->setState(0);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.3f, 6);
        break;
    case 8:
        newState = state;
        break;
    case 10:
        death();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.3f, 6);
        break;
    }
    if (newState != 1 && newState != 3)
        animRemove(&animation, (AnimationHeader *)resources[8].anim, 0.5f);
    state = newState;
}

void objectRemoveFromRunList(GameObject *o);

void Nightmare::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    creatureAdvanceAnimation(1.0f);
    slideBack(0.2f);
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
    case 5:
        if (bExitStatePersueIdle())
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}
