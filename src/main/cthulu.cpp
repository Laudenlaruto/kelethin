// Unit main/Cthulu.
#include "monsters.h"
#include "gameobject.h"

extern GameObject::resourceMap cthuluResourceMap[];
void objectAddToSlowRunList(GameObject *o);

Cthulu::Cthulu(Point3 pos, short heading, char **tags)
    : Creature(pos, heading, cthuluResourceMap, 10.0f, tags)
{
    radius = 20.0f;
    turnSpeed = 1.0f;
    createdFrame = frameNm;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    speedScale = 0.5f;
    f100 = 0;
    speedScale = (float)((double)((float)(int)eRand() * 0.0000152587890625f * 0.4f) + 0.3);
    radius = radius * speedScale;
    bodyOffset = speedScale * -15.0f;
    f3C0 = stunStart + eRand() % 600;
    f3C4 = eRand() & 1;
    f3C8 = 0;
    f3CC = eRand() & 1;
    flags64 |= 0x200002000LL;
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[9].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.2f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.2f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.9f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xB, 1.7f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x12, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xE, 1.0f, 4, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// f3C4 picks between two sets of animations (resources 9/19, 7/10, 3/18);
// states 0 and 5 idle, 1 and 3 walk, 6 and 13..16 one-shots (f3CC is set by 15 only), 8 a one-shot that waits for the
// current one, 9 the idle transition with the sets swapped, 10 dying.
void Cthulu::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 120;
        if (f3C4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 120 + 300;
        if (f3C4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (f3C0 < stunStart) {
            if (!f3C4) {
                animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0x803);
                animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0.1f, 0x808);
                f3C4 = 1;
            } else {
                animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0x803);
                f3C4 = 0;
            }
            f3C0 = stunStart + eRand() % 300 + 300;
            animGlobalSync(&animation);
        } else if (state != 6 && state != 13 && state != 14 && state != 15 && state != 16) {
            if (f3C4)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0x803);
            else
                animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0x803);
            animGlobalSync(&animation);
        }
        break;
    case 5:
        if (f3C4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 3);
        break;
    case 6:
        if (f3C4)
            animAddOneShot(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 0.1f, 0x808);
        else {
            animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 0x808);
        }
        f3CC = 0;
        break;
    case 13:
        animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.1f, 0.1f, 8);
        f3CC = 0;
        break;
    case 14:
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 8);
        f3CC = 0;
        break;
    case 15:
        animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0.1f, 0x808);
        f3CC = 1;
        break;
    case 16:
        animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0.1f, 0x808);
        f3C8 = stunStart + eRand() % 300 + 120;
        f3CC = 0;
        break;
    case 8:
        if (f3C4 || (state == 6 && (animation.status & 8)) || state == 9)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0.1f, 0x10);
        break;
    case 9:
        if (f3C4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.3f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.3f, 3);
        break;
    case 10:
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.8f, 0.4f, 2.0f, 0.25f, 0);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.3f, 6);
        death();
        break;
    }
    state = newState;
}

// While it is lashing out (state 15, once its speed scale is over a half) everything it touches that can be hurt takes a
// hit, and it goes on to state 3; otherwise the common handling.
void Cthulu::msg_moveCollision(GameObject **others)
{
    if (state == 15 && speedScale > 0.5f) {
        GameObject **p;
        if (*(int *)others) {
            p = others;
            do {
                GameObject *o = *p;
                p++;
                if (o->flags & 0x40)
                    gameAttackResolver(o, this, (float)statA, (float)statB, 100000, 0, 0, 0x40041, 0, false);
            } while (*(int *)p);
        }
        setState(3);
        return;
    }
    Creature::msg_moveCollision(others);
}
