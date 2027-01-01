// WoodElfSoldier::msg_run (main/WoodElfSoldier), on its own.
#include "monsters.h"
#include "vec.h"

void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void objectAddToSlowRunList(GameObject *o);
extern "C" int sprintf(char *buf, const char *fmt, ...);

// variant is the kind of soldier: 0 fights hand to hand, 1 commands and shoots, 2 follows a commander, 3 does both. A commander with nothing to
// do may shoot over the edge of his platform (state 14).
void WoodElfSoldier::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    if (!active)
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.2f);
    updateEnemy();
    moveArrow();
    switch (state) {
    case 0:
        if (variant == 2 && !commanderValid())
            joinCommander();
        if (flash.burnTime > 0.0f) {
            setState(7);
        } else if (enemyInZone(400.0f, 0x7FFF)) {
            setState(3);
        } else if (enemyInZone(500.0f, 0x3E80)) {
            setState(3);
        } else if (bFarFromHome()) {
            setState(1);
        } else if (f100 < stunStart) {
            if (variant == 1 && bNextToEdge())
                setState(14);
            else
                setState(1);
        }
        break;
    case 1:
        if (flash.burnTime > 0.0f) {
            setState(7);
        } else if (enemyInZone(400.0f, 0x7FFF)) {
            setState(0);
        } else if (enemyInZone(500.0f, 0x3E80)) {
            setState(0);
        } else {
            int there = steerAndRouteToPosition(wanderTarget);
            if (there || f100 < stunStart)
                setState(0);
        }
        break;
    case 2:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else if (!smartWander())
            setState(0);
        break;
    case 7:
        if (f100 > stunStart)
            flee2(this);
        else
            setState(0);
        break;
    case 3:
        if (enemies.first) {
            if (flash.burnTime > 0.0f) {
                setState(7);
            } else if (variant == 1 || variant == 3) {
                if (variant == 3 && enemyInZone(60.0f, 0xBB8))
                    setState(6);
                else if (enemyInZone(400.0f, 0x1770))
                    setState(15);
                else
                    steerAndRouteToEnemy();
            } else if (variant == 2) {
                if (commanderValid()) {
                    Point3 at = ((GameObject *)f3C0.first->object)->pos;
                    Point3 dir = ((GameObject *)enemies.first->object)->pos - ((GameObject *)f3C0.first->object)->pos;
                    dir *= 1.0f / sqrtf(dot(dir, dir));
                    dir *= 50.0f;
                    if (steerAndRouteToPosition(at + dir))
                        setState(13);
                } else {
                    if (enemyInZone(70.0f, 0x7D0))
                        setState(6);
                    else if (enemyInZone(70.0f, 0x7FFF))
                        turnToFaceEnemy();
                    else
                        steerAndRouteToEnemy();
                }
            } else {
                if (enemyInZone(60.0f, 0xBB8))
                    setState(6);
                else if (enemyInZone(60.0f, 0x7FFF))
                    turnToFaceEnemy();
                else
                    steerAndRouteToEnemy();
            }
        } else {
            setState(0);
        }
        break;
    case 5:
        if (variant == 3 && enemyInZone(60.0f, 0xBB8))
            setState(6);
        else if (variant == 1 && enemyInZone(400.0f, 0x1770))
            setState(15);
        else if (variant == 2 && enemyInZone(70.0f, 0x7D0))
            setState(6);
        else if (variant == 0 && enemyInZone(60.0f, 0xBB8))
            setState(6);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 13:
        if (!enemies.first) {
            setState(0);
        } else {
            turnToFaceEnemy();
            if (f100 < stunStart)
                setState(3);
        }
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(60.0f, statA, statB, statC, 0x40008, 0);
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
            Point3 target = ((GameObject *)enemies.first->object)->pos;
            if (adv & 1) {
                chunkSet &= ~0x400;
                activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
                target.z += ((GameObject *)enemies.first->object)->height * 0.5f;
                Point3 from(pos.x, pos.y, pos.z + 58.0f);
                short yaw = creatureFindLeadYaw((GameObject *)enemies.first->object, 400.0f);
                short turn = yaw - heading;
                if (turn > 1000)
                    yaw = heading + 1000;
                else if (turn < -1000)
                    yaw = heading - 1000;
                yaw = yaw + (int)(eRand() % 1800) - 900;
                Point3 vel = target - from;
                vel *= 1.0f / sqrtf(dot(vel, vel));
                vel.x = icos(yaw);
                vel.y = isin(yaw);
                vel *= 400.0f;
                vel.z += (int)((unsigned)syncRand() % 60) - 30;
                char name[0x40];
                sprintf(name, "swsh_arrow%d.anm", (eRand() & 3) + 1);
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
                new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(0, (_modelHeader *)item::globalItem[0].resource0,
                                                                      (_texture *)item::globalItem[0].resource1, from, vel, yaw - 0x4000, this, 0, 0,
                                                                      statA, statB / 2, 0, 0, statC, 4, 0);
            }
            if (adv & 2) {
                chunkSet |= 0x400;
                activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
            }
            if (animation.status & 8)
                turnToFace(0, target);
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 14:
        if (adv & 1) {
            chunkSet &= ~0x400;
            activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
            char name[0x40];
            sprintf(name, "swsh_arrow%d.anm", (eRand() & 3) + 1);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            arrowActive = 1;
            arrowPos = Point3(pos.x, pos.y, pos.z + 58.0f);
            arrowYaw = heading;
        }
        if (adv & 2) {
            chunkSet |= 0x400;
            activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
        }
        if (animation.status & 8)
            TurnToFaceEdge();
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(0);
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
        if (animation.status & 0x80)
            objectAddToSlowRunList(this);
        if ((adv & 0x10) && !(flags & 2)) {
            Point3 at;
            at.x = pos.x - icos(heading) * 20.0f;
            at.y = pos.y - isin(heading) * 20.0f;
            at.z = pos.z;
            floorAdd(at, eRand(), (int)(eRand() % 10 + 20), 0, 1);
        }
        if ((adv & 2) && !(flags & 2))
            flags |= 1;
        break;
    }
}
