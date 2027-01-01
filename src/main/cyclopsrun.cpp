// Cyclops::msg_run (main/Cyclops), on its own.
#include "monsters.h"
#include "web.h"
#include "vec.h"

void *blockAlloc(int size);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
void floorAdd(Point3 pos, short heading, float size, int a, int b);

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// The cyclops beats and kicks (states 6 and 13), stamps up a cloud of dust (14), spits a gob of poison (15) and lets off gas at who stands
// behind him (16). Every step (bits 4 and 8 of the animation's marks) raises dust.
void Cyclops::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    if (adv & 4) {
        Point3 at;
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 3, &at, 0, 1.0f);
        generateDust(at);
    } else if (adv & 8) {
        Point3 at;
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 2, &at, 0, 1.0f);
        generateDust(at);
    }
    slideBack(0.2f);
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
    case 2:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else if (!smartWander())
            setState(0);
        break;
    case 3:
        if (enemies.first) {
            if (f3C0 < stunStart && alternateEnemyInZone(0.0f, 100.0f, heading - 0x7FFF, 5000)) {
                setState(16);
            } else if (enemyInZone(100.0f, 1000)) {
                unsigned short which = eRand() % 6;
                if (which == 0)
                    setState(14);
                else if (which == 1)
                    setState(15);
                else
                    setState(6);
            } else if (enemyInZone(100.0f, 0xBB8)) {
                setState(13);
            } else if (enemyInZone(100.0f, 0x7FFF)) {
                turnToFaceEnemy();
            } else {
                steerAndRouteToEnemy();
            }
        } else {
            setState(0);
        }
        break;
    case 5:
        if (enemyInZone(100.0f, 1000)) {
            unsigned short which = eRand() % 6;
            if (which == 0)
                setState(14);
            else if (which == 1)
                setState(15);
            else
                setState(6);
        }
        if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
    case 13:
    case 14:
    case 15:
    case 16:
        if (enemies.first) {
            if (state == 14) {
                if (adv & 1) {
                    Point3 at(pos.x + icos(heading) * 80.0f, pos.y + isin(heading) * 80.0f, pos.z + 36.0f);
                    new (blockAlloc(sizeof(dustCloud))) dustCloud(at, 300, 40, 0, 1);
                    soundPlaySequence((AnimationHeader *)resources[25].anim, this, 1.0f);
                }
            } else if (state == 15) {
                if (adv & 1) {
                    Point3 target = ((GameObject *)enemies.first->object)->pos;
                    Point3 from(pos.x + icos(heading) * 10.0f, pos.y + isin(heading) * 10.0f, pos.z + 120.0f);
                    for (int i = 0; i < 1; i++) {
                        short yaw = 0x4000 - iatan2(target.x - pos.x, target.y - pos.y);
                        short turn = yaw - heading;
                        if (turn > 4000)
                            yaw = heading + 4000;
                        else if (turn < -4000)
                            yaw = heading - 4000;
                        yaw = yaw + (int)(eRand() % 2000) - 1000;
                        Point3 vel(icos(yaw) * 260.0f, isin(yaw) * 260.0f, -150.0f + (int)(eRand() % 15));
                        new (blockAlloc(sizeof(PoisonProjectile)))
                            PoisonProjectile(resources, 19, 20, 21, 23, from, vel, heading - 0x4000, randf(this) * 0.5f + 0.5f, this);
                    }
                    soundPlaySequence((AnimationHeader *)resources[22].anim, this, 1.0f);
                }
            } else if (state == 16) {
                if (adv & 1) {
                    Point3 at(pos.x - icos(heading) * 80.0f, pos.y - isin(heading) * 80.0f, pos.z + 36.0f);
                    new (blockAlloc(sizeof(poisonGasSpell))) poisonGasSpell(at, 300, 40, 1, this, 5);
                    soundPlaySequence((AnimationHeader *)resources[24].anim, this, 1.0f);
                }
            } else if (adv & 1) {
                Point3 at;
                modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, chunkSet & 0x10 ? 4 : 5, &at, 0, 1.0f);
                generateDust(at);
                produceMeleeDamage(60.0f, statA, statB, statC, 0x100001, 0);
            }
        }
        if (!(animation.status & 8))
            setState(3);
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
            objectRemoveFromRunList(this);
        if ((adv & 1) && !(flags & 2)) {
            Point3 at = pos;
            at.x += icos(heading) * 100.0f;
            at.y += isin(heading) * 100.0f;
            floorAdd(at, eRand(), (int)(eRand() % 10 + 40), 0, 1);
        }
        if ((adv & 2) && !(flags & 2))
            flags |= 1;
        break;
    }
}
