// LavaMonster::msg_run (main/LavaMonster), on its own.
#include "monsters.h"
#include "lavamonster.h"
#include "insphere.h"
#include "vec.h"

void *blockAlloc(int size);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
extern ParticleDef lavaSparkParticle, lavamonsterParticle1, lavamonsterParticle2;

// (as in lavamonster.cpp; retail has it inlined here)
inline LavaBomb::LavaBomb(_modelHeader *model, _texture *tex, Point3 at, Point3 dir, int h, Creature *owner, AnimationHeader *anim, int a, int b, int c,
                          int d, int e)
    : MissileWeapon(0, model, tex, at, dir, h, owner, 0, 0, a, b, c, d, e, 1, 0)
{
    f1C8 = anim;
}

inline float distance(const Point3 *a, const Point3 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// The monster waits as a block (f418), strikes from near (states 6 and 14) and throws lava (15), which glows in its hands while f3C0 is set. When it
// dies it breaks into 15 pieces (f41C) or burns out (f3C8).
void LavaMonster::msg_run()
{
    if (!(flags64 & 0x800))
        newDamageHandler(getModel());
    if (everyFrame(getModel()))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.2f);
    updateEnemy();
    move2(Point3(0.0f, 0.0f, 0.0f));
    switch (state) {
    case 13:
        if (enemies.first)
            heading = iatan2(((GameObject *)enemies.first->object)->pos.y - pos.y, ((GameObject *)enemies.first->object)->pos.x - pos.x);
        if (enemyInZone(300.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(400.0f, 0x3E80))
            setState(0);
        break;
    case 0:
        flags64 &= ~0x800;
        if (f418 != true) {
            if (!(animation.status & 0x20)) {
                if (enemyInZone(400.0f, 0x7FFF))
                    setState(3);
                else if (enemyInZone(500.0f, 0x3E80))
                    setState(3);
                else if (f100 < stunStart)
                    setState(1);
            } else if (enemies.first) {
                heading = iatan2(((GameObject *)enemies.first->object)->pos.y - pos.y, ((GameObject *)enemies.first->object)->pos.x - pos.x);
            }
        }
        break;
    case 1:
        if (enemyInZone(300.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(400.0f, 0x3E80))
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone(radius + 40.0f, 6000)) {
            setState(6);
        } else if (enemyInZone(150.0f, 2000)) {
            setState(14);
        } else if (f3C4 < hitPoints && quiet) {
            if (enemyInZone(400.0f, 8000))
                setState(15);
            else
                steerAndRouteToEnemy();
        } else {
            if (enemyInZone(radius + 20.0f, 0x7FFF))
                turnToFaceEnemy();
            else
                steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(radius + 40.0f, 6000))
            setState(6);
        else if (enemyInZone(400.0f, 8000))
            setState(15);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 1, &attack);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 14:
        if (enemies.first) {
            if (adv & 1) {
                if (eRand() % 3 == 0)
                    produceMeleeDamage(60.0f, statA, statB, statC, 0x80001, &attack);
                else
                    produceMeleeDamage(60.0f, statA, statB, statC, 0x40001, &attack);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 15:
        if (enemies.first) {
            Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
            findEnemyLeadPosition(400.0f, &target);
            if (adv & 1) {
                f3C0 = true;
            } else if (adv & 2) {
                f3C0 = false;
                Point3 from;
                from.x = pos.x + icos(heading) * 25.0f;
                from.y = pos.y + isin(heading) * 25.0f;
                from.z = pos.z + 80.0f;
                modelGetCharAttachmentPos(getModel(), pos, heading, &animation, 0, &from, 0, 1.0f);
                short yaw = 0x4000 - iatan2(target.x - from.x, target.y - from.y);
                short turn = yaw - heading;
                if (turn > 4000)
                    yaw = heading + 4000;
                else if (turn < -4000)
                    yaw = heading - 4000;
                Creature *who = (Creature *)enemies.first->object;
                if (who->flags == 0x40) {
                    int spread = (int)(sqrtf(who->vel2.x * who->vel2.x + who->vel2.y * who->vel2.y) * 20.0f + 1.0f);
                    yaw += (int)eRand() % (spread * 2) - spread;
                } else {
                    yaw += (int)(eRand() % 2000) - 1000;
                }
                Point3 vel(icos(yaw) * 400.0f, isin(yaw) * 400.0f, 0.0f);
                float seconds = distance(&pos, &target) * 0.0025f;
                vel.z = ((int)(eRand() % 40) + 80.0f) * seconds;
                new (blockAlloc(sizeof(LavaBomb)))
                    LavaBomb((_modelHeader *)resources[28].anim, (_texture *)resources[29].anim, from, vel, heading - 0x4000, this,
                             (AnimationHeader *)resources[31].anim, statA * 2, statB * 2, 0, 0, statC);
                soundPlaySequence((AnimationHeader *)resources[30].anim, this, 1.0f);
                f100 = eRand() % 30 + 30;
            }
            if (animation.status & 8)
                turnToFace(0, target);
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
            setState(3);
        break;
    case 10:
        c28 = 0x50;
        if (f41C) {
            if (adv & 4) {
                soundPlaySequence((AnimationHeader *)resources[31].anim, this, 1.0f);
                int points = modelGetNmShadowPoints(getModel());
                for (int i = 0; i < points; i++) {
                    int n = (int)eRand() % points;
                    Point3 at;
                    float spin;
                    modelGetShadowPos(getModel(), &animation, pos, heading, n, &at, &spin, 0, speedScale);
                    Point3 v = randomPoint(this) * 30.36f;
                    v.z += 12.65f;
                    P_AddParticle(&lavaSparkParticle, &at, &v, 0.0f);
                }
                for (int i = 5; i < 20; i++)
                    new (blockAlloc(sizeof(PhProp))) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id, (char *)resources[1].id,
                                                            (char *)resources[2].id, 1 << i, 0x100, 0, 1.0f);
                flags |= 0x4002;
                flags64 |= 0x20000000000LL;
                objectRemoveFromRunList(this);
            }
        } else {
            if (f3C8 > 0.3f) {
                f3C8 -= 0.005f;
                if (!(stunStart & 3)) {
                    float amount = f3C8 * 6.0f;
                    int points = modelGetNmShadowPoints(getModel());
                    for (int i = 0; i < amount; i++) {
                        int n = (int)eRand() % points;
                        Point3 at;
                        float spin;
                        modelGetShadowPos(getModel(), &animation, pos, heading, n, &at, &spin, 0, speedScale);
                        Point3 v;
                        inSphere(this, &v);
                        v *= 10.0f;
                        v.z *= 10.0f;
                        P_AddParticle(&lavamonsterParticle2, &at, &v, 0.0f);
                    }
                }
            } else {
                objectRemoveFromRunList(this);
            }
        }
        break;
    }
    if (state != 10 && !(stunStart & 3)) {
        int points = modelGetNmShadowPoints(getModel());
        for (int i = 0; i < 6; i++) {
            int n = (int)eRand() % points;
            Point3 at;
            float spin;
            modelGetShadowPos(getModel(), &animation, pos, heading, n, &at, &spin, 0, speedScale);
            Point3 v;
            inSphere(this, &v);
            v *= 10.0f;
            v.z *= 10.0f;
            P_AddParticle(&lavamonsterParticle2, &at, &v, 0.0f);
        }
    }
    if (f3C0) {
        Point3 at, v;
        Point3 from;
        int i;
        from.x = pos.x + icos(heading) * 25.0f;
        from.y = pos.y + isin(heading) * 25.0f;
        from.z = pos.z + 80.0f;
        modelGetCharAttachmentPos(getModel(), pos, heading, &animation, 0, &from, 0, 1.0f);
        for (i = 0; i < 7; i++) {
            at = randomPoint(this);
            at *= radius;
            at += from;
            inSphere(this, &v);
            v *= 10.0f;
            v.z *= 10.0f;
            P_AddParticle(&lavamonsterParticle1, &at, &v, 0.0f);
        }
        for (i = 0; i < 1; i++) {
            at = randomPoint(this);
            at *= radius;
            at += from;
            inSphere(this, &v);
            v *= 10.0f;
            v.z *= 10.0f;
            P_AddParticle(&lavamonsterParticle2, &at, &v, 0.0f);
        }
    }
}
