// Goblin::msg_run (main/Goblin), on its own.
#include "../ptrint.h"
#include "monsters.h"
#include "skillobjects.h"
#include "vec.h"

void *blockAlloc(int size);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
extern "C" int sprintf(char *buf, const char *fmt, ...);
void objectAddToSlowRunList(GameObject *o);
extern float worldDifficulty;
extern Skill *skills[];

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// In the plane.
inline float distance2(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

// f3CC is the kind of goblin: 4 has a bow, 5 casts (frost, or calls back somebody dead that it sees), the others strike. f3C0 is where its enemy was
// last: now and then it walks round him (state 4). f470 says that it melts away when it is dead.
void Goblin::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    if (state != 8)
        slideBack(0.5f);
    updateEnemy();
    switch (state) {
    case 0:
        if (f3CC == 4 && enemyInZone2(0.0f, 300.0f, heading, 0x7FFF, 0.0f, 1))
            setState(3);
        else if (f3CC == 4 && enemyInZone2(0.0f, 400.0f, heading, 0x3E80, 0.0f, 1))
            setState(3);
        else if (enemyInZone(300.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(400.0f, 0x3E80))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (f3CC == 4 && enemyInZone2(0.0f, 300.0f, heading, 0x7FFF, 0.0f, 1))
            setState(0);
        else if (f3CC == 4 && enemyInZone2(0.0f, 400.0f, heading, 0x3E80, 0.0f, 1))
            setState(0);
        else if (enemyInZone(300.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(400.0f, 0x3E80))
            setState(0);
        else 
            smartWander();
        break;
    case 2:
        if (f3CC == 4 && enemyInZone2(0.0f, 300.0f, heading, 0x7FFF, 0.0f, 1))
            setState(0);
        else if (f3CC == 4 && enemyInZone2(0.0f, 400.0f, heading, 0x3E80, 0.0f, 1))
            setState(0);
        else if (enemyInZone(300.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(400.0f, 0x3E80))
            setState(0);
        else if (!smartWander())
            setState(0);
        break;
    case 14:
        if (f100 > stunStart && enemies.first)
            flee2(((GameObject *)enemies.first->object));
        else
            setState(0);
        break;
    case 3:
        if (enemies.first) {
            if (f3CC == 4 || f3CC == 5) {
                if (enemyInZone(90.0f, 0x7FFF))
                    setState(14);
                else if (enemyInZone2(0.0f, 400.0f, heading, 6000, 0.0f, 1))
                    setState(6);
                else
                    steerAndRouteToEnemy();
            } else {
                if (enemyInZone(radius + 30.0f, 6000)) {
                    setState(6);
                } else if (enemyInZone(radius + 30.0f, 0x7FFF)) {
                    turnToFaceEnemy();
                } else if (f3CC > 0 && objectIsCrowded(((GameObject *)enemies.first->object), 400.0f, radius * 3.0f, 0)) {
                    setState(13);
                } else if (eRand() % 30 == 0 && creature::numInRegion(((GameObject *)enemies.first->object)->pos, ((GameObject *)enemies.first->object)->radius * 1.75f) < 3) {
                    int side = iatan2(((GameObject *)enemies.first->object)->pos.y - pos.y, ((GameObject *)enemies.first->object)->pos.x - pos.x) - ((GameObject *)enemies.first->object)->heading;
                    if (side > -0x4000 && side < 0x4000)
                        setState(4);
                    else
                        steerAndRouteToEnemy();
                } else {
                    steerAndRouteToEnemy();
                }
                f3C0 = ((GameObject *)enemies.first->object)->pos;
            }
        } else {
            setState(0);
        }
        break;
    case 4:
        if (enemies.first) {
            if (enemyInZone(radius + 30.0f, 6000))
                setState(6);
            else if (eRand() % 30 == 0 && distance2(((GameObject *)enemies.first->object)->pos, f3C0) < 0.99999995f)
                setState(3);
            else
                steerAndRouteToEnemy();
            f3C0 = ((GameObject *)enemies.first->object)->pos;
        } else {
            setState(0);
        }
        break;
    case 13:
        if (enemies.first) {
            if (f3CC == 5) {
                if (enemyInZone(90.0f, 0x7FFF))
                    setState(14);
                else if (f3D0 < stunStart)
                    setState(3);
            } else {
                if (f100 < stunStart)
                    setState(3);
                else if (!objectIsCrowded(((GameObject *)enemies.first->object), 400.0f, radius * 3.0f, 1))
                    setState(3);
            }
            turnToFaceEnemy();
        } else {
            setState(0);
        }
        break;
    case 5:
        if (enemies.first) {
            if ((f3CC == 4 || f3CC == 5) && enemyInZone2(0.0f, 400.0f, heading, 6000, 0.0f, 1))
                setState(6);
            if (!(f3CC == 4 || f3CC == 5) && enemyInZone(radius + 30.0f, 6000))
                setState(6);
            else if (bExitStatePersueIdle())
                setState(3);
        } else {
            setState(3);
        }
        break;
    case 15:
        if (f100 < stunStart)
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (f3CC == 4) {
                Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
                findEnemyLeadPosition(400.0f, &target);
                if (adv & 1) {
                    f3E4 = false;
                    Point3 from(pos.x, pos.y, pos.z + height * 0.5f + 12.0f);
                    Point3 dir;
                    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &from, &dir, speedScale);
                    short yaw = creatureFindLeadYaw(((GameObject *)enemies.first->object), 400.0f);
                    Point3 vel(icos(yaw) * 400.0f, isin(yaw) * 400.0f, (int)(eRand() % 60) - 30);
                    char name[0x40];
                    sprintf(name, "swsh_arrow%d.anm", (eRand() & 3) + 1);
                    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
                    switch ((ptrint)fD0) {
                    case 1:
                        new (blockAlloc(sizeof(ColdArrowProjectile))) ColdArrowProjectile(from, yaw, this, (int)worldDifficulty, skills[44]);
                        break;
                    case 2:
                        new (blockAlloc(sizeof(ExplodeArrowProjectile))) ExplodeArrowProjectile(from, yaw, this, (int)worldDifficulty, skills[47]);
                        break;
                    case 3:
                        new (blockAlloc(sizeof(FireArrowProjectile))) FireArrowProjectile(from, yaw, this, (int)worldDifficulty, skills[43]);
                        break;
                    default:
                        new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(0, (_modelHeader *)item::globalItem[0].resource0,
                                                                              (_texture *)item::globalItem[0].resource1, from, vel, yaw - 0x4000,
                                                                              this, 0, 0, statA, statB, 0, 0, statC, 4, 0);
                        break;
                    }
                }
                if (adv & 2)
                    f3E4 = true;
                if (animation.status & 8)
                    turnToFace(0, target);
            } else if (f3CC == 5) {
                Point3 at = pos;
                modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &at, 0, 1.0f);
                Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
                findEnemyLeadPosition(400.0f, &target);
                if (adv & 1) {
                    int spell = eRand() % 3;
                    Creature *dead = (Creature *)ISeeDeadPeople(300.0f);
                    if (dead && randf(this) < 0.5f)
                        spell = 3;
                    switch (spell) {
                    case 0: {
                        int damage = skills[58]->evaluateRampAtRank(0, (int)worldDifficulty, this);
                        int radius = skills[58]->evaluateRampAtRank(1, (int)worldDifficulty, this) * 12;
                        int frames = skills[58]->evaluateRampAtRank(2, (int)worldDifficulty, this) * 60;
                        float speed = skills[58]->evaluateRampAtRank(3, (int)worldDifficulty, this);
                        Point3 way;
                        way.x = icos(heading) * speed;
                        way.y = isin(heading) * speed;
                        way.z = 0.0f;
                        new (blockAlloc(sizeof(FrostStormSpell))) FrostStormSpell(target, frames, radius, damage, this, way);
                        break;
                    }
                    case 1: {
                        glow.r = 0;
                        glow.g = 128;
                        glow.b = 255;
                        glow.a = 50;
                        glow.r2 = 0;
                        glow.g2 = 128;
                        glow.b2 = 255;
                        glow.pad = 150;
                        short yaw = creatureFindLeadYaw(((GameObject *)enemies.first->object), 350.0f);
                        new (blockAlloc(sizeof(ShockOfFrost)))
                            ShockOfFrost(pos + Point3(0.0f, 0.0f, height * 0.5f), yaw, (int)worldDifficulty, this, skills[23]);
                        break;
                    }
                    case 2: {
                        glow.r = 80;
                        glow.g = 128;
                        glow.b = 255;
                        glow.a = 50;
                        glow.r2 = 80;
                        glow.g2 = 128;
                        glow.b2 = 255;
                        glow.pad = 150;
                        short yaw = creatureFindLeadYaw(((GameObject *)enemies.first->object), 340.0f);
                        new (blockAlloc(sizeof(ShockProjectile)))
                            ShockProjectile(pos + Point3(0.0f, 0.0f, height * 0.5f), yaw, this, skills[37], (int)worldDifficulty);
                        break;
                    }
                    case 3:
                        glow.r = 0;
                        glow.g = 128;
                        glow.b = 255;
                        glow.a = 50;
                        glow.r2 = 0;
                        glow.g2 = 128;
                        glow.b2 = 255;
                        glow.pad = 150;
                        dead->setState(16);
                        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_heal.anm"), dead, 1.0f);
                        break;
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
                else if (f3D4)
                    flags64 |= 0x200;
                if (f3E0 && !(animation.status & 8))
                    turnToFaceEnemy();
            }
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0) {
            if (f3CC == 5) {
                f3D0 = stunStart + eRand() % 180 + 180;
                setState(13);
            } else {
                setState(3);
            }
        }
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 8:
        if (!(animation.status & 0x10) && !(animation.status & 0x20))
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80)
            objectAddToSlowRunList(this);
        if ((adv & 1) && !(flags & 2)) {
            Point3 at = pos;
            floorAdd(at, eRand(), (int)(eRand() % 10 + 20), 0, 1);
        }
        if ((adv & 2) && !(flags & 2))
            flags |= 1;
        if (f470 && (animation.status & 0x80)) {
            f474 += 0.35f;
            f3C = pos.z - f474;
            if (f474 > 24.0f) {
                flags |= 0x4002;
                objectAddToDeleteList(this);
            }
        }
        break;
    }
}
