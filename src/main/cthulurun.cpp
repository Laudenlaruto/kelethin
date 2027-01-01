// Cthulu::msg_run (main/Cthulu), on its own.
#include "skillbase.h"
#include "monsters.h"
#include "web.h"
#include "vec.h"
#include "attribute.h"

void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
extern float worldDifficulty;
extern Skill *skills[];

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// How strong a skill is at this difficulty.
inline int powerOf(Skill *skill) { return skill->evaluateCreatureRampAtRank(0, (int)worldDifficulty); }

// It strikes in three ways (6, 13, 14), the last two only while f3C4 is not set, lunges (15), and spits at where its enemy will be (16).
void Cthulu::msg_run()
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
            bool near = enemyInZone(radius + 40.0f, 5000);
            bool changed = f3C4;
            if (changed & near) {
                setState(6);
            } else if (!f3C4 && enemyInZone(radius + 40.0f, 5000)) {
                unsigned short way = eRand() % 3;
                if (way == 0)
                    setState(6);
                else if (way == 1)
                    setState(13);
                else
                    setState(14);
            } else if (!f3C4 && !f3CC && enemyInZone(radius + 100.0f, 5000)) {
                setState(15);
            } else if (f3C8 < stunStart && enemyInZone(radius + 300.0f, 5000)) {
                setState(16);
            } else if (enemyInZone(radius + 40.0f, 0x7FFF)) {
                turnToFaceEnemy();
            } else {
                steerAndRouteToEnemy();
            }
        }
        break;
    case 5:
        if (enemyInZone(radius + 40.0f, 5000))
            setState(6);
        else if (enemyInZone(radius + 300.0f, 5000))
            setState(16);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1) {
                item::description d;
                if (eRand() % 10 == 0) {
                    int power = powerOf(skills[26]);
                    setAttribute(&d, 23, power, power, 0);
                }
                produceMeleeDamage(36.0f, statA, statB, statC, 0x10008, &d);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8)) {
            if (f3C4)
                f3C0 = eRand() % 1;
            setState(3);
        }
        break;
    case 13:
        if (enemies.first) {
            if (adv & 1) {
                item::description d;
                if (eRand() % 10 == 0) {
                    int power = powerOf(skills[26]);
                    setAttribute(&d, 23, power, power, 0);
                }
                produceMeleeDamage(36.0f, statA, statB, statC, 0x10008, &d);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 14:
        if (enemies.first) {
            if (adv & 1) {
                item::description d;
                if (eRand() % 10 == 0) {
                    int power = powerOf(skills[26]);
                    setAttribute(&d, 23, power, power, 0);
                }
                produceMeleeDamage(36.0f, statA, statB, statC, 0x10008, &d);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 15:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1) {
                item::description d;
                if (eRand() % 10 == 0) {
                    int power = powerOf(skills[26]);
                    setAttribute(&d, 23, power, power, 0);
                }
                produceMeleeDamage(36.0f, statA, statB, statC, 0x10008, &d);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 16:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
            findEnemyLeadPosition(400.0f, &target);
            if (adv & 1) {
                Point3 from(pos.x + icos(heading) * 10.0f, pos.y + isin(heading) * 10.0f, pos.z + 24.0f);
                for (int i = 0; i < 1; i++) {
                    short yaw = 0x4000 - iatan2(target.x - pos.x, target.y - pos.y);
                    short turn = yaw - heading;
                    if (turn > 4000)
                        yaw = heading + 4000;
                    else if (turn < -4000)
                        yaw = heading - 4000;
                    yaw = yaw + (int)(eRand() % 2000) - 1000;
                    Point3 vel(icos(yaw) * 400.0f, isin(yaw) * 400.0f, 0.0f);
                    float far = sqrtf(distanceSq(pos, target)) * 0.0025f;
                    vel.z = ((int)(eRand() % 30) + 80.0f) * far;
                    new (blockAlloc(sizeof(PoisonProjectile)))
                        PoisonProjectile(resources, 21, 22, 23, 25, from, vel, heading - 0x4000, randf(this) * 0.5f + 0.5f, this);
                }
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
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
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        if (adv & 4) {
            if (!(flags & 2))
                floorAdd(pos, eRand(), (int)(eRand() % 10) + 30, 3, 1);
        }
        break;
    }
}
