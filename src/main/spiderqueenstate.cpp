// SpiderQueen::setState (main/SpiderQueen), on its own.
#include "webstrand.h"
#include "gameobject.h"
#include "creature.h"
#include "monsters.h"
#include "vec.h"

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animSetToEnd(AnimationState *a);

// The queen's states: 0 idle, 1 wander, 3 walk, 5 and 9 stand, 6, 13 and 15 to 20 her attacks (mode is which one), 8 hurt (by where the blow came from),
// 10 dead, with the sac of venom for a treasure.
void SpiderQueen::setState(int newState)
{
    int st = newState;
    if (setStateProcessing(&st))
        return;
    if (st != 3)
        moveSpeed = 120.0f;
    switch (st) {
    case 0:
        f100 = stunStart + eRand() % 300 + 120;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.3f, 3);
        break;
    case 3:
        moveSpeed = 120.0f;
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.3f, 3);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 3);
        break;
    case 20:
        animAddOneShot(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 0.1f, 8);
        f3C0 = false;
        break;
    case 19:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[17].anim, 0.1f, 0.1f, 8);
        break;
    case 16:
        animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0.1f, 8);
        mode = 16;
        f3C0 = false;
        break;
    case 17:
        if (enemies.first) {
            GameObject *o = (GameObject *)enemies.first->object;
            if ((short)(iatan2(o->pos.y - pos.y, o->pos.x - pos.x) - heading) > 0)
                animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0.1f, 8);
            else
                animAddOneShot(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0.1f, 8);
        }
        f3C0 = false;
        mode = 17;
        break;
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.1f, 0.1f, 8);
        mode = 6;
        break;
    case 15:
        animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.01f, 0.1f, 8);
        f3C0 = false;
        mode = 15;
        break;
    case 18:
        animAddOneShot(&animation, (AnimationHeader *)resources[16].anim, 0.01f, 0.1f, 8);
        mode = 18;
        break;
    case 13:
        web.reset();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[21].anim, 0.1f, 0.1f, 8);
        f100 = 0;
        mode = 13;
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.1f, 3);
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9 || state == 20) {
            st = state;
            break;
        }
        if ((state == 6 || state == 18) && (animation.status & 8)) {
            st = state;
            break;
        }
        if (enemies.first) {
            Creature *o = (Creature *)enemies.first->object;
            if (o->flags & 0x20)
                o->slideSpeed = 0;
        }
        if (hurtDir > -0x2000 && hurtDir < 0x2000) {
            animAddOneShot(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0.1f, 0x10);
        } else if (hurtDir > 0x2000 && hurtDir < 0x6000) {
            animAddOneShot(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0.1f, 0x10);
        } else if (hurtDir < -0x2000) {
            if (hurtDir > -0x6000)
                animAddOneShot(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 0.1f, 0x10);
            else
                animAddOneShot(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 0.1f, 0x10);
        } else {
            animAddOneShot(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 0.1f, 0x10);
        }
        break;
    case 10: {
        radius = 65.0f;
        dropTreasure(pos + Point3(icos(heading) * 60.0f, isin(heading) * 60.0f, 0.0f), heading, 36.0f, 1.0f, 6.0f, 1.0f, 6.0f, 1.0f, "venomsac");
        flags &= ~1;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[5].anim, 0.3f, 6);
        if (flags & 2)
            animSetToEnd(&animation);
        death();
        break;
    }
    }
    state = st;
}
