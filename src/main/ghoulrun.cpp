// Ghoul::msg_run (main/Ghoul), on its own.
#include "monsters.h"
#include "vec.h"

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void floorAdd(Point3 pos, short heading, float size, int a, int b);

// It steps aside (state 16, f3C4 is where to) after every blow. Its corpse lies a while, moves again, and is gone.
void Ghoul::msg_run()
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
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x4650))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x4650))
            setState(3);
        else
            smartWander();
        break;
    case 13:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x4650))
            setState(3);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone(radius + 20.0f, 0x1388)) {
            setState(6);
        } else if (enemyInZone(90.0f, 0xBB8)) {
            unsigned short which = eRand() & 1;
            if (!which)
                setState(17);
            else
                setState(16);
        } else if (objectIsCrowded((GameObject *)enemies.first->object, radius * 6.0f, radius * 3.0f, 0)) {
            setState(14);
        } else if (enemyInZone(radius + 20.0f, 0x7FFF)) {
            turnToFaceEnemy();
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 0x1388))
            setState(6);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 16:
        if (adv & 1)
            f3C8 = true;
        if (adv & 2)
            f3C8 = false;
        if (adv & 4)
            setState(3);
        if (f3C8) {
            float speed = moveSpeed;
            if (slowPct > 0 && slowPct <= 60)
                speed *= (60 - slowPct) * 0.016666666f;
            Point3 step(icos(f3C4) * speed, isin(f3C4) * speed, 0.0f);
            move2(step);
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 14:
        if (enemies.first) {
            if (f100 < stunStart)
                setState(3);
            else if (!objectIsCrowded((GameObject *)enemies.first->object, radius * 6.0f, radius * 3.0f, 1))
                setState(3);
            turnToFaceEnemy();
        } else {
            setState(0);
        }
        break;
    case 6:
        if (enemies.first) {
            if (adv & 2)
                produceMeleeDamage(36.0f, statA, statB, statC, 1, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(16);
        break;
    case 17:
        if (enemies.first) {
            if (adv & 2)
                produceMeleeDamage(80.0f, statA, statB, statC, 1, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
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
    case 15:
        if (stunStart > f3C0) {
            animAddOneShot(&animation, (AnimationHeader *)resources[17].anim, 0.1f, 2.0f, 0);
            setState(3);
        }
        break;
    case 10:
        if ((animation.status & 0x80) && (animation.status & 8)) {
            flags |= 1;
            f3C0 = stunStart + eRand() % 120;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[27].anim, 0.1f, 0x13);
        } else if ((animation.status & 0x10) && stunStart > f3C0) {
            f3C0 = stunStart + eRand() % 120;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[26].anim, 0.1f, 0x23);
        } else if ((animation.status & 0x20) && stunStart > f3C0) {
            f3C0 = (int)(stunStart + 90.0f);
            animAddTransitionTo(&animation, (AnimationHeader *)resources[8 + eRand() % 7].anim, 1.0f, 3);
            flags |= 1;
            Point3 at = pos;
            at.x -= icos(heading) * 20.0f;
            at.y -= isin(heading) * 20.0f;
            floorAdd(at, eRand(), (int)(eRand() % 10 + 25), 0, 1);
        } else if (!(animation.status & 0x38) && stunStart > f3C0) {
            objectRemoveFromRunList(this);
        }
        break;
    }
}
