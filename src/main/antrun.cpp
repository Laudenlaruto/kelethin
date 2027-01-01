// Ant::msg_run (main/Ant), on its own.
#include "../ptrint.h"
#include "skillbase.h"
#include "monsters.h"
#include "insphere.h"
#include "web.h"
#include "vec.h"

void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
extern float worldDifficulty;
extern Skill *skills[];
extern ParticleDef ectopileParticle1_007D7170;

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// Gives what an attack does besides: the power of a skill at this difficulty and up to a fifth more, in the slot that holds `type` or a free one.
inline void addHarm(item::description *d, int type, Skill *skill, GameObject *who)
{
    int least = skill->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
    int most = least + (int)(least * 0.2f * randf(who));
    int seconds = 0;
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == -1 || d->attributes[i].type == type) {
            item::attribute *a = &d->attributes[i];
            d->attributes[i].type = type;
            d->attributes[i].value = least;
            d->attributes[i].v1 = most;
            a->v2 = seconds;
            break;
        }
    }
}

// Kind 1 also spits poison (state 13). fD0 says what its bite does besides. An ant that was called up (flag 0x1000000) sinks into the ground
// when it is dead: f3CC is how deep, taken off its height for the time of this function.
void Ant::msg_run()
{
    if (flags64 & 0x1000000)
        pos.z += f3CC;
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    if (kind == 2)
        slideBack(0.0f);
    else
        slideBack(0.5f);
    updateEnemy();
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
        if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (enemies.first) {
            if (enemyInZone(radius + 20.0f, 6000))
                setState(6);
            else if (kind == 1 && f3D4 < stunStart && enemyInZone(270.0f, 6000))
                setState(13);
            else if (enemyInZone(radius + 20.0f, 0x7FFF))
                turnToFaceEnemy();
            else
                steerAndRouteToEnemy();
        } else {
            setState(0);
        }
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 6000))
            setState(6);
        else if (kind != 2 && bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1) {
                switch ((ptrint)fD0) {
                case 1: {
                    item::description d;
                    addHarm(&d, 21, skills[13], this);
                    produceMeleeDamage(36.0f, statA, statB, statC, 8, &d);
                    break;
                }
                case 2: {
                    item::description d;
                    addHarm(&d, 23, skills[26], this);
                    produceMeleeDamage(36.0f, statA, statB, statC, 8, &d);
                    break;
                }
                default:
                    produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
                    break;
                }
                f3C4 = 1;
            }
            if (!f3C4 && kind != 2)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 13:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1) {
                Point3 target = ((GameObject *)enemies.first->object)->pos;
                Point3 from(pos.x + icos(heading) * 10.0f, pos.y + isin(heading) * 10.0f, pos.z + 12.0f);
                for (int i = 0; i < 1; i++) {
                    short yaw = 0x4000 - iatan2(target.x - pos.x, target.y - pos.y);
                    short turn = yaw - heading;
                    if (turn > 4000)
                        yaw = heading + 4000;
                    else if (turn < -4000)
                        yaw = heading - 4000;
                    yaw = yaw + (int)(eRand() % 2000) - 1000;
                    Point3 vel(icos(yaw) * 300.0f, isin(yaw) * 300.0f, 80.0f + (int)(eRand() % 15));
                    soundPlaySequence((AnimationHeader *)lumpFindResource("ant.lmp", "spel_ant_spit.anm"), this, 1.0f);
                    new (blockAlloc(sizeof(PoisonProjectile)))
                        PoisonProjectile(resources, 15, 16, 17, 19, from, vel, heading - 0x4000, randf(this) * 0.5f + 0.5f, this);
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
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(0);
        break;
    case 10:
        if (flags64 & 0x1000000) {
            if (!f3D0) {
                if (animation.status & 0x80) {
                    f3D0 = true;
                    f100 = stunStart;
                }
            } else {
                if (stunStart - f100 > 80) {
                    for (int i = 0; i < 3; i++) {
                        Point3 at, vel;
                        inSphere(this, &at);
                        at *= 20.75f;
                        at.z = at.z * 0.75f + 0.07f;
                        inSphere(this, &vel);
                        vel *= 4.75f;
                        vel.z = 0.0f;
                        at += pos;
                        P_AddParticle(&ectopileParticle1_007D7170, &at, &vel, 0.0f);
                    }
                    f3CC += 0.15f;
                    f3C = pos.z - f3CC;
                }
                if (stunStart - f100 > 240)
                    objectAddToDeleteList(this);
            }
        } else if (animation.status & 0x80) {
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
    if (flags64 & 0x1000000)
        pos.z -= f3CC;
}
