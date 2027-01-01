// BlackWidow::msg_run (main/BlackWidow), on its own.
#include "monsters.h"
#include "attribute.h"
#include "insphere.h"
#include "vec.h"

void floorAdd(Point3 pos, short heading, float size, int a, int b);
extern ParticleDef ectopileParticle1_007D7210;

// She throws a web at whom she can pull (states 13 and 14: thrown, holding) and bites (6), or jumps with poison (15). One that was called up
// (flag 0x1000000) loses its parts when it is dead and sinks into the ground, like the ants.
void BlackWidow::msg_run()
{
    if (flags64 & 0x1000000)
        pos.z += f3CC;
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.5f);
    updateEnemy();
    web.run(Point3(pos.x, pos.y, pos.z + 10.0f), stunStart);
    web.draw(Point3(pos.x, pos.y, pos.z + 10.0f));
    switch (state) {
    case 16:
        if (adv & 1)
            flags64 &= ~0x200000;
        if (animation.status & 0x80) {
            flags &= ~1;
            flags64 &= ~0x800;
            setState(0);
        }
        break;
    case 0:
        if (enemyInZone(300.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(300.0f, 0x4650))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(300.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(300.0f, 0x4650))
            setState(3);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone(radius + 30.0f, 2000)) {
            if (eRand() % 6 == 0)
                setState(15);
            else
                setState(6);
        } else if ((((GameObject *)enemies.first->object)->flags & 0x20) && ((Creature *)enemies.first->object)->slideSpeed == 0.0f && f3C0 < stunStart
                   && enemyInZone(500.0f, 3000)) {
            setState(13);
        } else if (enemyInZone(radius + 30.0f, 0x7FFF)) {
            turnToFaceEnemy();
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(radius + 30.0f, 2000)) {
            if (eRand() % 6 == 0)
                setState(15);
            else
                setState(6);
        } else if (enemies.first && (((GameObject *)enemies.first->object)->flags & 0x20) && ((Creature *)enemies.first->object)->slideSpeed == 0.0f
                   && f3C0 < stunStart && enemyInZone(500.0f, 3000)) {
            setState(13);
        } else if (bExitStatePersueIdle()) {
            setState(3);
        }
        break;
    case 6:
        if (enemies.first) {
            if (adv & 2)
                produceMeleeDamage(36.0f, statA, statB, statC, 4, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 15:
        if (enemies.first) {
            if (f3C4) {
                float speed = moveSpeed;
                if (slowPct > 0 && slowPct <= 60)
                    speed *= (60 - slowPct) * 0.016666666f;
                Point3 step(icos(heading) * speed, isin(heading) * speed, 0.0f);
                if (move2(step) & 2)
                    f3C4 = false;
            }
            if (adv & 2) {
                f3C4 = false;
                item::description d;
                setAttribute(&d, 23, statA, statB, 0);
                produceMeleeDamage(36.0f, statA, statB, statC, 0x10004, &d);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 13:
        if (enemies.first && (((GameObject *)enemies.first->object)->flags & 0x20) && (adv & 1))
            web.start(Point3(pos.x, pos.y, pos.z + 10.0f), (Creature *)enemies.first->object, 300.0f, stunStart);
        if (web.bActive()) {
            if (web.f0C)
                setState(14);
        } else {
            setState(3);
        }
        break;
    case 14:
        if (!web.bActive())
            setState(3);
        if (enemies.first) {
            if (enemyInZone(radius + 30.0f, 2000)) {
                web.breakWeb();
                setState(15);
            }
            turnToFaceEnemy();
        }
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
        if ((adv & 4) && !(flags & 2))
            floorAdd(pos, eRand(), (int)(eRand() % 10 + 50), 6, 1);
        if (flags64 & 0x1000000) {
            if (!f3C4) {
                if (animation.status & 0x80) {
                    f3C4 = true;
                    f3C8 = stunStart;
                }
            } else {
                if (f3C8 == stunStart - 10)
                    loseBodyPart(0);
                if (f3C8 == stunStart - 20)
                    loseBodyPart(1);
                if (f3C8 == stunStart - 30)
                    loseBodyPart(2);
                if (f3C8 == stunStart - 40)
                    loseBodyPart(3);
                if (f3C8 == stunStart - 50)
                    loseBodyPart(4);
                if (f3C8 == stunStart - 60)
                    loseBodyPart(5);
                if (f3C8 == stunStart - 70)
                    loseBodyPart(6);
                if (f3C8 == stunStart - 80)
                    loseBodyPart(7);
                if (stunStart - f3C8 > 80) {
                    for (int i = 0; i < 3; i++) {
                        Point3 at, vel;
                        inSphere(this, &at);
                        at *= 20.75f;
                        at.z = at.z * 0.75f + 0.07f;
                        inSphere(this, &vel);
                        vel *= 4.75f;
                        vel.z = 0.0f;
                        at += pos;
                        P_AddParticle(&ectopileParticle1_007D7210, &at, &vel, 0.0f);
                    }
                    f3CC += 0.15f;
                    f3C = pos.z - f3CC;
                }
                if (stunStart - f3C8 > 240)
                    objectAddToDeleteList(this);
            }
        } else if (animation.status & 0x80) {
            objectRemoveFromRunList(this);
        }
        break;
    }
    if (flags64 & 0x1000000)
        pos.z -= f3CC;
}
