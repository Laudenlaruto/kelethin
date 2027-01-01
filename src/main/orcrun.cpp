// Orc::msg_run (main/Orc), on its own.
#include "../ptrint.h"
#include "monsters.h"
#include "skillobjects.h"
#include "vec.h"

void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
extern "C" int sprintf(char *buf, const char *fmt, ...);
void objectAddToSlowRunList(GameObject *o);
extern float worldDifficulty;
extern Skill *skills[];

// In the plane.
inline float distance2(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

// The skill, as far as msg_run reads it: the vptr sits at 0x60.
// f45C is the kind of orc: 0 and 1 follow a commander, 2 and 3 (f46C) command, 4 has a bow, 5 casts (calls back somebody dead that he sees, else
// lets poison rain). f3C0 is where his enemy was last: now and then he walks round him (state 4).
void Orc::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.4f);
    updateEnemy();
    switch (state) {
    case 0:
        if ((f45C == 0 || f45C == 1) && !commanderValid())
            joinCommander();
        if (f45C == 4 && enemyInZone2(0.0f, 400.0f, heading, 0x7FFF, 0.0f, 1))
            setState(3);
        else if (f45C == 4 && enemyInZone2(0.0f, 500.0f, heading, 0x3E80, 0.0f, 1))
            setState(3);
        else if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (f45C == 4 && enemyInZone2(0.0f, 400.0f, heading, 0x7FFF, 0.0f, 1))
            setState(3);
        else if (f45C == 4 && enemyInZone2(0.0f, 500.0f, heading, 0x3E80, 0.0f, 1))
            setState(3);
        else if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else 
            smartWander();
        break;
    case 2:
        if (f45C == 4 && enemyInZone2(0.0f, 400.0f, heading, 0x7FFF, 0.0f, 1))
            setState(3);
        else if (f45C == 4 && enemyInZone2(0.0f, 500.0f, heading, 0x3E80, 0.0f, 1))
            setState(3);
        else if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else if (!smartWander())
            setState(0);
        break;
    case 14:
        if (f100 > stunStart && enemies.first) {
            if (wanderTarget.x != 0.0f && wanderTarget.y != 0.0f)
                steerAndRouteToPosition(wanderTarget);
            else
                flee2(((GameObject *)enemies.first->object));
        } else {
            setState(0);
        }
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (f45C == 0 || f45C == 1 || f45C == 2 || f45C == 3) {
            if (enemyInZone(radius + 30.0f, 6000)) {
                setState(6);
            } else if (enemyInZone(radius + 30.0f, 0x7FFF)) {
                turnToFaceEnemy();
            } else if ((f45C == 2 || f45C == 3) && f46C > 0) {
                setState(13);
            } else if (f45C == 1 && creature::numInRegion(((GameObject *)enemies.first->object)->pos, ((GameObject *)enemies.first->object)->radius * 2.0f) >= 2) {
                setState(13);
            } else if (f45C == 0 && objectIsCrowded(((GameObject *)enemies.first->object), 500.0f, radius * 3.0f, 0)) {
                setState(13);
            } else if (!(f45C == 2 || f45C == 3) && eRand() % 30 == 0 && creature::numInRegion(((GameObject *)enemies.first->object)->pos, ((GameObject *)enemies.first->object)->radius * 1.75f) < 3) {
                int side = iatan2(((GameObject *)enemies.first->object)->pos.y - pos.y, ((GameObject *)enemies.first->object)->pos.x - pos.x) - ((GameObject *)enemies.first->object)->heading;
                if (side > -0x4000 && side < 0x4000)
                    setState(4);
                else
                    steerAndRouteToEnemy();
            } else {
                steerAndRouteToEnemy();
            }
            f3C0 = ((GameObject *)enemies.first->object)->pos;
        } else {
            if (enemyInZone(90.0f, 0x7FFF))
                setState(14);
            else if (enemyInZone2(0.0f, 400.0f, heading, 6000, 0.0f, 1))
                setState(6);
            else
                steerAndRouteToEnemy();
        }
        break;
    case 4:
        if (!enemies.first) {
            setState(0);
        } else {
            if (enemyInZone(radius + 30.0f, 6000))
                setState(6);
            else if (enemyInZone(radius + 30.0f, 0x7FFF))
                turnToFaceEnemy();
            if (eRand() % 30 == 0 && distance2(((GameObject *)enemies.first->object)->pos, f3C0) < 1.3333333f)
                setState(3);
            else
                steerAndRouteToEnemy();
            f3C0 = ((GameObject *)enemies.first->object)->pos;
        }
        break;
    case 13:
        if (!enemies.first) {
            setState(0);
        } else {
            if (f45C == 5) {
                if (enemyInZone(90.0f, 0x7FFF))
                    setState(14);
                else if (f460 < stunStart)
                    setState(3);
            } else if (f45C == 1 || f45C == 2 || f45C == 3) {
                if (enemyInZone(radius + 30.0f, 0x7FFF))
                    setState(3);
                else if ((f45C == 2 || f45C == 3) && f46C <= 0)
                    setState(3);
                else if (f45C == 1 && creature::numInRegion(((GameObject *)enemies.first->object)->pos, ((GameObject *)enemies.first->object)->radius * 2.0f) < 2)
                    setState(3);
            } else {
                if (enemyInZone(radius + 30.0f, 6000))
                    setState(3);
                else if (f100 < stunStart)
                    setState(3);
                else if (!objectIsCrowded(((GameObject *)enemies.first->object), 500.0f, radius * 3.0f, 1))
                    setState(3);
            }
            turnToFaceEnemy();
        }
        break;
    case 5:
        if ((f45C == 0 || f45C == 1 || f45C == 2 || f45C == 3) && enemyInZone(radius + 30.0f, 6000))
            setState(6);
        else if ((f45C == 4 || f45C == 5) && enemyInZone2(0.0f, 400.0f, heading, 6000, 0.0f, 1))
            setState(6);
        if (bExitStatePersueIdle())
            setState(3);
        break;
    case 16:
        if (f100 < stunStart)
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (f45C == 4) {
                Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
                findEnemyLeadPosition(400.0f, &target);
                if (adv & 1) {
                    f464 = false;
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
                        new (blockAlloc(sizeof(ColdArrowProjectile)))
                            ColdArrowProjectile(pos + Point3(0.0f, 0.0f, height * 0.5f + 12.0f), yaw, this, (int)worldDifficulty, skills[44]);
                        break;
                    case 2:
                        new (blockAlloc(sizeof(ExplodeArrowProjectile)))
                            ExplodeArrowProjectile(pos + Point3(0.0f, 0.0f, height * 0.5f + 12.0f), yaw, this, (int)worldDifficulty, skills[47]);
                        break;
                    case 3:
                        new (blockAlloc(sizeof(FireArrowProjectile)))
                            FireArrowProjectile(pos + Point3(0.0f, 0.0f, height * 0.5f + 12.0f), yaw, this, (int)worldDifficulty, skills[43]);
                        break;
                    default:
                        new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(0, (_modelHeader *)item::globalItem[0].resource0,
                                                                              (_texture *)item::globalItem[0].resource1, from, vel, yaw - 0x4000,
                                                                              this, 0, 0, statA, statB, 0, 0, statC, 4, 0);
                        break;
                    }
                }
                if (adv & 2)
                    f464 = true;
                if (animation.status & 8)
                    turnToFace(0, target);
            } else if (f45C == 5) {
                Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
                findEnemyLeadPosition(400.0f, &target);
                if (adv & 1) {
                    Creature *dead = (Creature *)ISeeDeadPeople(300.0f);
                    if (dead) {
                        glow.r = 0;
                        glow.g = 0x80;
                        glow.b = 0xFF;
                        glow.a = 0x32;
                        glow.r2 = 0;
                        glow.g2 = 0x80;
                        glow.b2 = 0xFF;
                        glow.pad = 0x96;
                        dead->setState(17);
                        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_heal.anm"), dead, 1.0f);
                    } else {
                        glow.r = 0;
                        glow.g = 0xFF;
                        glow.b = 0;
                        glow.a = 0x32;
                        glow.r2 = 0;
                        glow.g2 = 0xFF;
                        glow.b2 = 0;
                        glow.pad = 0x64;
                        new (blockAlloc(sizeof(PoisonRain)))
                            PoisonRain((int)worldDifficulty, this, target, skills[24], (AnimationHeader *)resources[45].anim);
                    }
                }
                if (animation.status & 8)
                    turnToFace(0, target);
            } else {
                if (adv & 3) {
                    if (((GameObject *)enemies.first->object)->flags & 0x40)
                        produceMeleeDamage(36.0f, statA, statB, statC, 8, &attack);
                    else
                        produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, &attack);
                    if ((adv & 1) && eRand() % 5 == 0)
                        setState(3);
                }
                if (animation.status & 8)
                    turnToFaceEnemy();
            }
        }
        if (!(animation.status & 8)) {
            f100 = f100 - 1;
            if (f458)
                flags64 |= 0x200;
        }
        if (f100 <= 0) {
            if (f45C == 5) {
                f460 = stunStart + eRand() % 180 + 180;
                setState(13);
            } else {
                setState(3);
            }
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
        if (animation.status & 0x80)
            objectAddToSlowRunList(this);
        if ((adv & 1) && !(flags & 2)) {
            Point3 at = pos;
            at.x -= icos(heading) * 30.0f;
            at.y -= isin(heading) * 30.0f;
            floorAdd(at, eRand(), (int)(eRand() % 10 + 30), 0, 1);
        }
        if ((adv & 2) && !(flags & 2))
            flags |= 1;
        break;
    }
}
