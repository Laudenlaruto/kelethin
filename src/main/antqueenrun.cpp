// AntQueen::msg_run (main/AntQueen), on its own.
#include "skillbase.h"
#include "monsters.h"
#include "attribute.h"
#include "vec.h"

void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void soundFadeStream(int stream);
extern float worldDifficulty;
extern Skill *skills[];

// The queen bites (state 6), strikes behind her (19) and stings (15 and 16), which freezes. When f3CC is over she looks for another place (13)
// and sends a wave of ants from there (18).
void AntQueen::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.5f);
    updateEnemy();
    switch (state) {
    case 0:
        subTurnAnimation();
        if (enemyInZone(400.0f, 0x7FFF) && animation.count < 4)
            setState(3);
        else if (enemyInZone(500.0f, 0x3E80) && animation.count < 4)
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        addTurnAnimation();
        if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else
            smartWander();
        break;
    case 3:
        addTurnAnimation();
        if (!enemies.first) {
            setState(0);
        } else {
            int roll = eRand() & 3;
            if (roll && enemyInZone(radius + 20.0f, 6000)) {
                setState(6);
            } else if (!roll && alternateEnemyInZone(0.0f, radius + 40.0f, heading - 0x7FFF, 6000)) {
                setState(19);
            } else {
                steerAndRouteToEnemy();
                if (f3CC < stunStart && animation.count < 4)
                    setState(14);
            }
        }
        break;
    case 5: {
        int roll = eRand() & 3;
        if (roll && enemies.first && enemyInZone(radius + 20.0f, 6000))
            setState(6);
        else if (!roll && enemies.first && alternateEnemyInZone(0.0f, radius + 40.0f, heading - 0x7FFF, 6000))
            setState(19);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    }
    case 13:
        addTurnAnimation();
        if (!enemies.first) {
            setState(0);
        } else if (f3CC < stunStart) {
            turnToFaceEnemy();
            if (enemyInZone(500.0f, 3000))
                setState(17);
        } else if (!(animation.status & 8)) {
            if (steerAndRouteToPosition(wanderTarget))
                f3CC = 0;
            else if (routeCount > 30)
                f3CC = 0;
        }
        break;
    case 14:
        addTurnAnimation();
        if (!enemies.first) {
            setState(0);
        } else if (f3CC < stunStart) {
            setState(13);
        } else if (!(animation.status & 8)) {
            if (enemyInZone(radius + 20.0f, 6000)) {
                setState(15);
                if (eRand() % 3 == 0)
                    f3CC = 0;
            } else if (enemyInZone(radius + 20.0f, 0x7FFF)) {
                turnToFaceEnemy();
            } else {
                steerAndRouteToEnemy();
            }
        }
        break;
    case 17:
        subTurnAnimation();
        if (!(animation.status & 8) && animation.count < 4)
            setState(3);
        break;
    case 6:
        subTurnAnimation();
        if (enemies.first) {
            if (adv & 1) {
                produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, 0);
                f3C4 = 1;
            }
            if (!f3C4)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 19:
        subTurnAnimation();
        if (adv & 1) {
            item::description d;
            int power = skills[26]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            setAttribute(&d, 23, power, power, 0);
            produceGeneralDamage(0.0f, 40.0f, heading + 0x7FFF, 3000, statA, statB, statC, 0x40008, &d);
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 18:
        subTurnAnimation();
        if (enemies.first && stunStart == f100 - 120) {
            Point3 at(pos.x + icos(heading) * (radius + 10.0f), pos.y + isin(heading) * (radius + 10.0f), pos.z);
            new (blockAlloc(sizeof(AntWave))) AntWave(((GameObject *)enemies.first->object), at, heading, 600);
        }
        if (f100 < stunStart && animation.count < 4)
            setState(3);
        break;
    case 15:
    case 16:
        subTurnAnimation();
        if (enemies.first) {
            if (adv & 1) {
                item::description d;
                int power = skills[26]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                setAttribute(&d, 23, power, power, 0);
                produceMeleeDamage(40.0f, statA, statB, statC, 0x10004, &d);
            }
            turnToFaceEnemy();
        }
        if (!(animation.status & 8)) {
            if (state == 16)
                setState(13);
            else
                setState(14);
        }
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 8:
        subTurnAnimation();
        if (!(animation.status & 0x10) && animation.count < 4)
            setState(3);
        break;
    case 10:
        subTurnAnimation();
        if (animation.status & 0x80) {
            soundFadeStream(0);
            objectRemoveFromRunList(this);
        }
        if ((adv & 1) && !(flags & 2)) {
            Point3 at;
            at.x = pos.x + icos(heading);
            at.y = pos.y + isin(heading);
            at.z = pos.z;
            floorAdd(at, eRand(), (int)((eRand() & 3) + 15), 6, 1);
        }
        break;
    }
}
