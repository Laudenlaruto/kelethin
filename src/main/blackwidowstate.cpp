// BlackWidow::setState (main/BlackWidow), on its own.
#include "monsters.h"
#include "web.h"
#include "gameobject.h"

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animSetToEnd(AnimationState *a);

// The widow's states: 0 idle, 1 wander, 3 walk, 5 and 9 stand, 6, 13, 14 and 15 her attacks, 8 hurt, 10 dead (a leg or two come off), 16 waiting in the pit.
void BlackWidow::setState(int newState)
{
    int st = newState;
    if (setStateProcessing(&st))
        return;
    if (st != 3)
        moveSpeed = 140.0f;
    switch (st) {
    case 0:
        f100 = stunStart + eRand() % 60 + 120;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.3f, 3);
        break;
    case 3:
        f3C0 = stunStart + eRand() % 180 + 180;
        moveSpeed = 140.0f;
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.3f, 3);
        break;
    case 5:
        if (state == 0x10)
            state = st;
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        break;
    case 6:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.01f, 0.01f, 8);
        f100 = eRand() % 15 + 15;
        break;
    case 15:
        f3C4 = true;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.01f, 0.1f, 8);
        f100 = eRand() % 15 + 15;
        break;
    case 13:
        web.reset();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 0.1f, 8);
        f100 = 0;
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        f3C0 = stunStart + 300;
        break;
    case 9:
        if (state == 0x10)
            st = 0x10;
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9 || state == 16)
            st = state;
        else if (state == 6 && (animation.status & 8))
            st = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0.1f, 0x10);
        break;
    case 10:
        f3C4 = false;
        loseBodyPart(eRand() & 7);
        if (eRand() % 3 == 0)
            loseBodyPart(8);
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.4f, 0.25f, "venomsac");
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8 + (eRand() & 3)].anim, 0.3f, 6);
        if (flags & 2)
            animSetToEnd(&animation);
        death();
        break;
    case 16:
        break;
    }
    state = st;
    if (state != 0x10) {
        flags64 &= ~0x800LL;
        if (state != 10)
            flags &= ~1;
    }
}
