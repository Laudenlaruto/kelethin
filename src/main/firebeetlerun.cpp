// FireBeetle::msg_run (main/FireBeetle), on its own.
#include "monsters.h"
#include "vec.h"

void *blockAlloc(int size);
void objectAddToSlowRunList(GameObject *o);
void floorAdd(Point3 pos, short heading, float size, int a, int b);

inline float distance(const Point3 *a, const Point3 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// On its way to an enemy the beetle turns aside to a point 45 degrees left or right again and again. From afar it charges (state 13) or spits
// fire where the enemy will be (14).
void FireBeetle::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.4f);
    updateEnemy();
    if (hoverTimer < stunStart) {
        if (hovering) {
            hoverTimer = stunStart + 15;
        } else {
            int ahead = heading;
            int turned = ahead + 0x2000;
            if (eRand() & 1)
                turned = ahead - 0x2000;
            short yaw = turned;
            Point3 aside(icos(yaw), isin(yaw), 0.0f);
            aside *= 100.0f;
            hoverTarget = pos + aside;
            hoverTimer = stunStart + 10;
        }
        hovering = !hovering;
    }
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(400.0f, 0x4650))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(400.0f, 0x4650))
            setState(3);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone(radius + 20.0f, 4000)) {
            setState(6);
        } else if (f3C4 < stunStart && !enemyInZone(100.0f, 0x7FFF) && enemyInZone(400.0f, 0xBB8)) {
            setState(14);
            createdFrame = frameNm;
            new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 36.0f), 255.0f, 155.0f, 0.0f, -96.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                              180.0f, 144.0f, 0.0f, 1.5f, this);
        } else if (!enemyInZone(200.0f, 0x7FFF) && enemyInZone(400.0f, 0x1F40)) {
            setState(13);
        } else if (enemyInZone(radius + 20.0f, 0x7FFF)) {
            turnToFaceEnemy();
        } else if (hovering) {
            steerAndRouteToPosition(hoverTarget);
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 4000)) {
            setState(6);
        } else if (f3C4 < stunStart && !enemyInZone(100.0f, 0x7FFF) && enemyInZone(400.0f, 0xBB8)) {
            setState(14);
            createdFrame = frameNm;
            new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 36.0f), 255.0f, 155.0f, 0.0f, -96.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                              180.0f, 144.0f, 0.0f, 1.5f, this);
        } else if (bExitStatePersueIdle()) {
            setState(3);
        }
        break;
    case 13:
        if (!enemies.first)
            setState(1);
        else if (stunStart >= f3C0)
            setState(3);
        else
            steerAndRouteToEnemy();
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(50.0f, statA, statB, statC, 8, &attack);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 14:
        if (enemies.first) {
            if (adv & 1) {
                Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
                findEnemyLeadPosition(300.0f, &target);
                Point3 from(pos.x + icos(heading) * 10.0f, pos.y + isin(heading) * 10.0f, pos.z + 5.0f);
                short yaw = 0x4000 - iatan2(target.x - pos.x, target.y - pos.y);
                short turn = yaw - heading;
                if (turn > 4000)
                    yaw = heading + 4000;
                else if (turn < -4000)
                    yaw = heading - 4000;
                yaw = yaw + (int)(eRand() % 1000) - 500;
                Point3 vel(icos(yaw) * 300.0f, isin(yaw) * 300.0f, 0.0f);
                float seconds = distance(&pos, &target) * 0.0033333332f;
                vel.z = ((int)(eRand() % 50) + 200.0f) * seconds;
                new (blockAlloc(sizeof(beetleProjectile)))
                    beetleProjectile(from, vel, heading - 0x4000, this, statA, statB, 0, 0, statC, (AnimationHeader *)resources[17].anim);
                soundPlaySequence((AnimationHeader *)resources[16].anim, this, 1.0f);
            }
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
        if (!(animation.status & 8))
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80) {
            flags |= 1;
            objectAddToSlowRunList(this);
        }
        if ((adv & 2) && !(flags & 2))
            floorAdd(pos, eRand(), (int)(eRand() % 20 + 35), 6, 1);
        break;
    }
}
