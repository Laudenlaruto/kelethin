// Arenabeast::msg_run (main/Arenabeast), on its own.
#include "monsters.h"
#include "vec.h"

void soundFadeStream(int stream);
void floorAdd(Point3 pos, short heading, float size, int a, int b);

// The beast has a blow for every side: it takes the first one that would reach its enemy, else the first that would reach anybody, and does not
// do the same twice in a row (f3C0).
void Arenabeast::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.0f);
    updateEnemy();
    move2(Point3(0.0f, 0.0f, 0.0f));
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (f100 < stunStart)
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else {
            if (f3C0 != 21 && enemyInZone2(0.0f, radius + 20.0f, heading, 4000, 0.6f, 0))
                setState(21);
            else if (f3C0 != 22 && enemyInZone2(0.0f, radius + 20.0f, heading + 0x4000, 0x2000, 0.6f, 0))
                setState(22);
            else if (f3C0 != 23 && enemyInZone2(0.0f, radius + 20.0f, heading - 0x4000, 0x2000, 0.6f, 0))
                setState(23);
            else if (enemyInZone2(0.0f, radius + 50.0f, heading, 4000, 0.6f, 0))
                setState(6);
            else if (enemyInZone2(0.0f, 150.0f, heading, 2000, 0.6f, 0))
                setState(18);
            else if (enemyInZone2(0.0f, 200.0f, heading, 1000, 0.6f, 0))
                setState(13);
            else if (f3C0 != 16 && enemyInZone2(150.0f, 200.0f, heading + 0x2000, 2000, 0.6f, 0))
                setState(16);
            else if (f3C0 != 17 && enemyInZone2(150.0f, 200.0f, heading - 0x2000, 2000, 0.6f, 0))
                setState(17);
            else if (f3C0 != 21 && alternateEnemyInZone(0.0f, radius + 20.0f, heading, 4000))
                setState(21);
            else if (f3C0 != 22 && alternateEnemyInZone(0.0f, radius + 20.0f, heading + 0x4000, 0x2000))
                setState(22);
            else if (f3C0 != 23 && alternateEnemyInZone(0.0f, radius + 20.0f, heading - 0x4000, 0x2000))
                setState(23);
            else if (alternateEnemyInZone(radius + 50.0f, 150.0f, heading, 2000))
                setState(18);
            else if (alternateEnemyInZone(150.0f, 200.0f, heading, 1000))
                setState(13);
            else if (f3C0 != 14 && alternateEnemyInZone(0.0f, 150.0f, heading + 0x60BF, 2000))
                setState(14);
            else if (f3C0 != 15 && alternateEnemyInZone(0.0f, 150.0f, heading - 0x60C1, 2000))
                setState(15);
            else if (f3C0 != 16 && alternateEnemyInZone(150.0f, 200.0f, heading + 0x2000, 4000))
                setState(16);
            else if (f3C0 != 17 && alternateEnemyInZone(150.0f, 200.0f, heading - 0x2000, 4000))
                setState(17);
            else if (enemyInZone(300.0f, 0x7FFF))
                turnToFaceEnemy();
            else
                steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemies.first) {
            if (enemyInZone2(0.0f, radius + 50.0f, heading, 4000, 0.6f, 0))
                setState(6);
            else if (enemyInZone2(0.0f, 150.0f, heading, 4000, 0.6f, 0))
                setState(18);
            else if (enemyInZone2(0.0f, 200.0f, heading, 1000, 0.6f, 0))
                setState(13);
            else if (enemyInZone2(150.0f, 200.0f, heading + 0x2000, 4000, 0.6f, 0))
                setState(16);
            else if (enemyInZone2(150.0f, 200.0f, heading - 0x2000, 4000, 0.6f, 0))
                setState(17);
            else if (alternateEnemyInZone(radius + 50.0f, 150.0f, heading, 4000))
                setState(18);
            else if (alternateEnemyInZone(150.0f, 200.0f, heading, 1000))
                setState(13);
            else if (f3C0 != 14 && alternateEnemyInZone(0.0f, 150.0f, heading + 0x60BF, 4000))
                setState(14);
            else if (f3C0 != 15 && alternateEnemyInZone(0.0f, 150.0f, heading - 0x60C1, 4000))
                setState(15);
            else if (alternateEnemyInZone(150.0f, 200.0f, heading + 0x2000, 4000))
                setState(16);
            else if (alternateEnemyInZone(150.0f, 200.0f, heading - 0x2000, 4000))
                setState(17);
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
    case 16:
    case 17:
    case 18:
        if (state == 6) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
        } else if (state == 18) {
            if (adv & 1)
                produceMeleeDamage(150.0f, statA, statB, statC, 8, 0);
        } else if (state == 13) {
            if (adv & 1)
                produceMeleeDamage(200.0f, statA, statB, statC, 8, 0);
        } else if (state == 14) {
            if (adv & 1)
                produceGeneralDamage(0.0f, 150.0f, heading + 0x60BF, 4000, statA, statB, statC, 8, 0);
        } else if (state == 15) {
            if (adv & 1)
                produceGeneralDamage(0.0f, 150.0f, heading - 0x60C1, 4000, statA, statB, statC, 8, 0);
        } else if (state == 16) {
            if (adv & 1)
                produceGeneralDamage(150.0f, 200.0f, heading + 0x2000, 4000, statA, statB, statC, 8, 0);
        } else if (state == 17) {
            if (adv & 1)
                produceGeneralDamage(150.0f, 200.0f, heading - 0x2000, 4000, statA, statB, statC, 8, 0);
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 21:
    case 22:
    case 23:
        if (adv & 1)
            produceMeleeDamage(150.0f, statA, statB, statC, 8, 0);
        if (adv & 0x10)
            f3C8 = 1;
        if (!(animation.status & 8))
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
    case 20:
        if (!(animation.status & 0x10)) {
            setState(3);
            f3C4 = eRand() % 300 + stunStart + 600;
        }
        break;
    case 19:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80) {
            soundFadeStream(0);
            objectRemoveFromRunList(this);
        }
        if ((adv & 0x10) && !(flags & 2)) {
            Point3 at = pos;
            floorAdd(at, eRand(), (int)(eRand() % 10 + 40), 0, 1);
        }
        break;
    }
}
