// SpiderQueen::msg_run (main/SpiderQueen), on its own.
#include "skillbase.h"
#include "monsters.h"
#include "web.h"
#include "insphere.h"
#include "particle.h"
#include "vec.h"

void *blockAlloc(int size);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void gameSetCameraShake(float amount, bool quiet);
void soundFadeStream(int stream);
float worldFindPointHeight(_worldHeader *w, Point3 at);
extern _worldHeader *world;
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

inline float distance(const Point3 *a, const Point3 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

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

// The queen throws a web (states 13 and 14), draws her enemy to her (15 to 17: it slides to the point where she bites), spits (18) and turns
// about when it is behind her (20). Where she has lost a leg she bleeds: f404 is the frame until when it gushes, for each attachment point.
void SpiderQueen::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(1200);
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.0f);
    updateEnemy();
    web.run(Point3(pos.x, pos.y, pos.z + 10.0f), stunStart);
    web.draw(Point3(pos.x, pos.y, pos.z + 10.0f));
    switch (state) {
    case 0:
        if (enemyInZone(600.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(600.0f, 0x4650))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(600.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(600.0f, 0x4650))
            setState(3);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone(600.0f, 0x7FFF) && !enemyInZone(600.0f, 0x4000)) {
            setState(20);
        } else if (enemyInZone(radius + 30.0f, 2000)) {
            setState(6);
        } else if (canGrab() && enemyInZone(450.0f, 3000)) {
            setState(13);
        } else if (canGrab() && enemyInZone(225.0f, 5000)) {
            setState(15);
        } else if (canGrab() && enemyInZone(250.0f, 5000)) {
            setState(16);
        } else if (canGrab() && enemyInZone(250.0f, 6000)) {
            setState(17);
        } else if (enemyInZone(450.0f, 3000)) {
            setState(18);
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(600.0f, 0x7FFF) && !enemyInZone(600.0f, 0x4000)) {
            setState(20);
        } else if (enemyInZone(radius + 30.0f, 2000)) {
            setState(6);
        } else if (canGrab() && enemyInZone(450.0f, 3000)) {
            setState(13);
        } else if (canGrab() && enemyInZone(225.0f, 5000)) {
            setState(15);
        } else if (canGrab() && enemyInZone(250.0f, 5000)) {
            setState(16);
        } else if (canGrab() && enemyInZone(250.0f, 6000)) {
            setState(17);
        } else if (enemyInZone(450.0f, 3000)) {
            setState(18);
        } else if (bExitStatePersueIdle()) {
            setState(3);
        }
        break;
    case 20:
        if (adv & 1)
            f3C0 = !f3C0;
        if (adv & 2)
            gameSetCameraShake(5.0f, false);
        if (f3C0 && enemies.first)
            turnToFaceEnemy();
        if (!(animation.status & 8))
            setState(3);
        break;
    case 19:
        if (adv & 1)
            gameSetCameraShake(4.0f, false);
        if (!(animation.status & 8))
            setState(3);
        break;
    case 16:
    case 17:
        if (enemies.first && (adv & 1) && (((GameObject *)enemies.first->object)->flags & 0x20) && ((Creature *)enemies.first->object)->slideSpeed == 0.0f)
            f3C0 = true;
        if (enemyInZone(250.0f, 5000)) {
            if (f3C0) {
                Point3 at = pos;
                at.x += icos(heading) * (radius + ((GameObject *)enemies.first->object)->radius + 30.0f);
                at.y += isin(heading) * (radius + ((GameObject *)enemies.first->object)->radius + 30.0f);
                modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &at, 0, 1.0f);
                if (((Creature *)enemies.first->object)->flags & 0x20) {
                    ((Creature *)enemies.first->object)->slideSpeed = distance2(((Creature *)enemies.first->object)->pos, at) * 6.0f;
                    ((Creature *)enemies.first->object)->hurtDir = iatan2(((Creature *)enemies.first->object)->pos.y - at.y, ((Creature *)enemies.first->object)->pos.x - at.x) - 0x7FFF;
                }
            }
        }
        if ((adv & 2) && enemyInZone(radius + 30.0f, 2000)) {
            item::description d;
            addHarm(&d, 23, skills[26], this);
            produceMeleeDamage(radius + 24.0f, statA, statB, statC, 0x10004, &d);
        }
        if (!(animation.status & 8)) {
            setState(3);
            if (enemies.first && (((Creature *)enemies.first->object)->flags & 0x20))
                ((Creature *)enemies.first->object)->slideSpeed = 0.0f;
        }
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1) {
                item::description d;
                addHarm(&d, 23, skills[26], this);
                produceMeleeDamage(radius + 24.0f, statA, statB, statC, 0x90004, &d);
            }
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 15:
        if (enemies.first) {
            if (adv & 1)
                f3C0 = true;
            if (adv & 4) {
                f3C0 = false;
                if (((Creature *)enemies.first->object)->flags & 0x20)
                    ((Creature *)enemies.first->object)->slideSpeed = 0.0f;
            }
            if (f3C0) {
                Point3 at = pos;
                at.x += icos(heading) * (radius + ((GameObject *)enemies.first->object)->radius + 30.0f);
                at.y += isin(heading) * (radius + ((GameObject *)enemies.first->object)->radius + 30.0f);
                modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &at, 0, 1.0f);
                if (((Creature *)enemies.first->object)->flags & 0x20) {
                    ((Creature *)enemies.first->object)->slideSpeed = distance2(((Creature *)enemies.first->object)->pos, at) * 15.0f;
                    ((Creature *)enemies.first->object)->hurtDir = iatan2(((Creature *)enemies.first->object)->pos.y - at.y, ((Creature *)enemies.first->object)->pos.x - at.x) - 0x7FFF;
                }
            }
            if (adv & 2) {
                item::description d;
                addHarm(&d, 23, skills[26], this);
                produceMeleeDamage(radius + 24.0f, statA, statB, statC, 0x10004, &d);
            }
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 18:
        if (!(animation.status & 8))
            setState(3);
        if (adv & 1) {
            Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
            findEnemyLeadPosition(300.0f, &target);
            Point3 from(pos.x + icos(heading) * 85.0f, pos.y + isin(heading) * 85.0f, pos.z + 36.0f);
            modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &from, 0, 1.0f);
            for (int i = 0; i < 2; i++) {
                short yaw = 0x4000 - iatan2(target.x - pos.x, target.y - pos.y);
                short turn = yaw - heading;
                if (turn > 4000)
                    yaw = heading + 4000;
                else if (turn < -4000)
                    yaw = heading - 4000;
                yaw = yaw + (int)(eRand() % 2000) - 1000;
                Point3 vel(icos(yaw) * 300.0f, isin(yaw) * 300.0f, 0.0f);
                float seconds = distance(&pos, &target) * 0.0033333332f;
                vel.z = ((int)(eRand() % 50) + 75.0f) * seconds;
                new (blockAlloc(sizeof(PoisonProjectile)))
                    PoisonProjectile(resources, 22, 23, 24, 26, from, vel, heading - 0x4000, randf(this) * 0.5f + 0.5f, this);
            }
        }
        break;
    case 13:
        if (enemies.first && (((GameObject *)enemies.first->object)->flags & 0x20) && (adv & 1))
            web.start(Point3(pos.x, pos.y, pos.z + 10.0f), ((Creature *)enemies.first->object), 300.0f, stunStart);
        if (web.bActive()) {
            if (web.f0C)
                setState(14);
        } else {
            setState(3);
        }
        break;
    case 14:
        if (!web.bActive()) {
            setState(3);
        } else if (enemies.first) {
            if (enemyInZone(radius + 50.0f, 2000)) {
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
        if ((adv & 8) && !(flags & 2)) {
            gameSetCameraShake(8.0f, false);
            floorAdd(pos, eRand(), 100.0f, 6, 1);
            soundFadeStream(0);
        }
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
    static ParticleDef BloodDropParticle(39, 108, 40, 53, 40, 87, 19, 0, 10.5f, 1.2f, -4.65f, 3, 0, 6, 0);
    Point3 at, dir, vel(0.0f, 0.0f, 0.0f);
    for (int i = 2; i < 8; i++) {
        if (f404[i] > stunStart || (f404[i] && eRand() % 10 == 0)) {
            modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, i, &at, &dir, speedScale);
            dir.z = 0.0f;
            float speed;
            if (f404[i] > stunStart)
                speed = (f404[i] - stunStart) / 20 * 36.0f;
            else
                speed = 16.0f;
            dir *= speed;
            dir += randomPoint(this) * 2.0f;
            vel = dir;
            P_AddParticle(&BloodDropParticle, &at, &vel, 0.0f);
            if (f404[i] > stunStart && eRand() % 20 == 0) {
                float ground = worldFindPointHeight(world, at);
                Point3 spot = at;
                spot.z = ground + 2.0f;
                floorAdd(spot, eRand(), (int)(eRand() & 7) + 16.0f, (eRand() & 1) + 4, 0);
            }
        }
    }
}
