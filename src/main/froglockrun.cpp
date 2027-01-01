// Froglock::msg_run (main/Froglock), on its own.
#include "../ptrint.h"
#include "skillobjects.h"
#include "monsters.h"
#include "vec.h"

void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
extern "C" int sprintf(char *buf, const char *fmt, ...);
int worldCheckForWater(_worldHeader *w, Point3 at, float depth, float *height);
extern _worldHeader *world;
extern float worldDifficulty;
extern Skill *skills[];

// The skill, as far as msg_run reads it: the vptr sits at 0x60.

// A froglock does not cross water: every eighth frame it looks whether there is any ahead (f451). f3C0 is how it fights: 16 with a bow.
void Froglock::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.5f);
    updateEnemy();
    move2(Point3(0.0f, 0.0f, 0.0f));
    if (((frameNm ^ frameSlot) & 7) == 0) {
        Point3 ahead(pos.x + icos(heading) * 130.0f, pos.y + isin(heading) * 130.0f, pos.z);
        if (worldCheckForWater(world, ahead, 12.0f, 0))
            f451 = 1;
        else
            f451 = 0;
    }
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(400.0f, 0x7FFF)) {
            setState(0);
        } else if (enemyInZone(500.0f, 0x3E80)) {
            setState(0);
        } else {
            smartWander();
            if (bCrossingWater())
                setState(1);
        }
        break;
    case 7:
        if (!bCrossingWater() && f100 > stunStart && enemies.first)
            flee2(((GameObject *)enemies.first->object));
        else
            setState(3);
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (f3C0 == 16) {
            if (enemyInZone(100.0f, 0x7FFF)) {
                setState(7);
            } else if (enemyInZone(400.0f, 6000)) {
                if (quiet)
                    setState(14);
                else
                    setState(13);
            } else {
                steerAndRouteToEnemy();
                if (bCrossingWater())
                    setState(3);
            }
        } else {
            if (enemyInZone(radius + 40.0f, 6000)) {
                setState(6);
            } else if (!enemyInZone(300.0f, 0x7FFF) && enemyInZone(450.0f, 1000)) {
                setState(15);
            } else if (enemyInZone(radius + 40.0f, 0x7FFF)) {
                turnToFaceEnemy();
            } else {
                steerAndRouteToEnemy();
                if (bCrossingWater())
                    setState(3);
            }
        }
        break;
    case 5:
        if (f3C0 == 16 && enemyInZone(400.0f, 6000))
            setState(13);
        else if (f3C0 != 16 && enemyInZone(radius + 20.0f, 6000))
            setState(6);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, &attack);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 13:
    case 14:
        if (!enemies.first) {
            setState(0);
        } else {
            Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
            findEnemyLeadPosition(400.0f, &target);
            if (adv & 1) {
                Point3 from(pos.x, pos.y, pos.z + 48.0f);
                short yaw = 0x4000 - iatan2(target.x - from.x, target.y - from.y);
                short turn = yaw - heading;
                if (turn > 1000)
                    yaw = heading + 1000;
                else if (turn < -1000)
                    yaw = heading - 1000;
                yaw = yaw + (int)(eRand() % 1800) - 900;
                Point3 vel(icos(yaw) * 400.0f, isin(yaw) * 400.0f, (int)(eRand() % 60) - 30);
                char name[0x40];
                sprintf(name, "swsh_arrow%d.anm", (eRand() & 3) + 1);
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
                switch ((ptrint)fD0) {
                case 1:
                    new (blockAlloc(sizeof(PoisonArrowProjectile)))
                        PoisonArrowProjectile(pos + Point3(0.0f, 0.0f, height * 0.5f + 12.0f), yaw, this, (int)worldDifficulty, skills[45]);
                    break;
                case 2:
                    new (blockAlloc(sizeof(ColdArrowProjectile)))
                        ColdArrowProjectile(pos + Point3(0.0f, 0.0f, height * 0.5f + 12.0f), yaw, this, (int)worldDifficulty, skills[44]);
                    break;
                case 3:
                    new (blockAlloc(sizeof(ExplodeArrowProjectile)))
                        ExplodeArrowProjectile(pos + Point3(0.0f, 0.0f, height * 0.5f + 12.0f), yaw, this, (int)worldDifficulty, skills[47]);
                    break;
                case 4:
                    new (blockAlloc(sizeof(FireArrowProjectile)))
                        FireArrowProjectile(pos + Point3(0.0f, 0.0f, height * 0.5f + 12.0f), yaw, this, (int)worldDifficulty, skills[43]);
                    break;
                default:
                    new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(0, (_modelHeader *)item::globalItem[0].resource0,
                                                                          (_texture *)item::globalItem[0].resource1, from, vel, yaw - 0x4000, this, 0,
                                                                          0, statA, statB / 2, 0, 0, statC, 4, 0);
                    break;
                }
            }
            if (animation.status & 8)
                turnToFace(0, target);
        }
        if (!(animation.status & 8)) {
            if (f3C0 == 16 && enemyInZone(100.0f, 0x7FFF))
                setState(7);
            f100 = f100 - 1;
        }
        if (f100 <= 0)
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(0);
        break;
    case 8:
    case 15:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        if ((adv & 0x10) && !(flags & 2)) {
            Point3 at = pos;
            floorAdd(at, eRand(), (int)(eRand() % 10 + 25), 0, 1);
        }
        break;
    }
    f450 = quiet;
    f452 = f451;
}
