// UndeadKnightClone::msg_run (main/UndeadKnight), on its own.
#include "gameobject.h"
#include "creature.h"
#include "monsters.h"
#include "fx.h"
#include "insphere.h"
#include "light.h"
#include "math3d.h"
#include "vec.h"

void *blockAlloc(int size);
extern "C" int strcmp(const char *a, const char *b);
void modelGetCharAttachmentMatrix(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Matrix34 *out, float speed);
extern GameObject::resourceMap udkResourceMap[];
extern ParticleDef udkParticle3, udkParticle4;
extern char levelName[];        // (the short name of the level at 0x51)

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// The knight's afterimage, made of dust and light. It fights as he does; when it dies it blows away (state 10) and his sword and shield are left.
void UndeadKnightClone::msg_run()
{
    if (f9FC)
        fxRunWeapon(&attack, (_modelHeader *)resources[22].anim, (fxWeaponState *)padA00, pos, heading, (_modelHeader *)resources[1].anim, &animation, 0.5f,
                    state == 6 || state == 13, 0, 1.0f, 0);
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.5f);
    updateEnemy();
    move2(Point3(0.0f, 0.0f, 0.0f));
    *(Point3 *)&light.x = pos + Point3(0.0f, 0.0f, 84.0f);
    lightUpdatePosition(&light);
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
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone(radius + 60.0f, 0x5B04)) {
            if ((int)(eRand() % 100) < 65)
                setState(16);
            else
                setState(14);
        } else if (enemyInZone(radius + 80.0f, 0x2AF8)) {
            if ((int)(eRand() % 100) < 65)
                setState(14);
            else
                setState(15);
        } else if (enemyInZone(radius + 80.0f, 6000)) {
            if ((int)(eRand() % 100) < 65)
                setState(13);
            else
                setState(15);
        } else if (enemyInZone(radius + 120.0f, 3000)) {
            if (frameNm >= f100)
                setState(17);
            else
                steerAndRouteToEnemy();
        } else if (!enemyInZone(300.0f, 0x7FFF) && strcmp(levelName + 0x51, "battle3") == 0) {
            setState(10);
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(radius + 40.0f, 6000))
            setState(6);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 14:
        if (enemies.first) {
            if (adv & 7)
                produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, 0);
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 15:
        if (enemies.first) {
            if (adv & 7)
                produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, 0);
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 16:
        if (enemies.first) {
            if (adv & 7)
                produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, 0);
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 17:
        if (enemies.first) {
            if (adv & 7)
                produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, 0);
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 13:
        if (enemies.first) {
            if (adv & 7)
                produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, 0);
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 8:
        setState(3);
        break;
    case 9:
        setState(3);
        break;
    case 10: {
        int points = 0;         // (retail divides by it)
        Point3 at, v;
        float spin;
        for (int i = 0; i < 500; i++) {
            modelGetShadowPos(getModel(), &animation, pos, heading, (int)eRand() % points, &at, &spin, 0, speedScale);
            Point3 off;
            inSphere(this, &off);
            at += off * 10.0f;
            inSphere(this, &v);
            v *= 24.0f;
            P_AddParticle(&udkParticle4, &at, &v, 0.0f);
        }
        float volume = 0.0f;
        int count = modelGetNmShadowPoints(getModel());
        for (int i = 0; i < count; i++) {
            Point3 at;
            float size;
            modelGetShadowPos(getModel(), &animation, pos, heading, i, &at, &size, 0, speedScale);
            volume += size * size * size;
            while (volume > 0.0f) {
                volume -= 800000000000.0f;
                float spread = size * 0.00001f * 35.35f;
                Point3 from((randf(this) - 0.5f) * spread, (randf(this) - 0.5f) * spread, (randf(this) - 0.5f) * spread);
                from += at;
                Point3 vel;
                inSphere(this, &vel);
                vel *= 24.0f;
                if (bodyOffset != 0.0f) {
                    Point3 drift(icos(heading) * bodyOffset, isin(heading) * bodyOffset, 0.0f);
                    from += drift;
                }
                P_AddParticle(&udkParticle4, &from, &vel, 0.0f);
            }
        }
        if (f100 <= frameNm) {
            f9FC = 0;
            Matrix34 sword;
            modelGetCharAttachmentMatrix((_modelHeader *)udkResourceMap[1].anim, pos, heading, &animation, 0, &sword, speedScale);
            new (blockAlloc(sizeof(PhProp))) PhProp(Point3(0.0f, 0.0f, 0.0f), &sword, "udk.lmp", "sword.vif", "sword.tex", 1, 0x4101, 0, speedScale);
            fA88 = 0;
            Matrix34 shield;
            modelGetCharAttachmentMatrix((_modelHeader *)udkResourceMap[1].anim, pos, heading, &animation, 1, &shield, speedScale);
            new (blockAlloc(sizeof(PhProp))) PhProp(Point3(0.0f, 0.0f, 0.0f), &shield, "udk.lmp", "shield.vif", "shield.tex", 1, 0x4101, 0, speedScale);
            objectAddToDeleteList(this);
            objectRemoveFromRunList(this);
        }
        break;
    }
    default:
        setState(3);
        break;
    }
    int points = modelGetNmShadowPoints(getModel());
    Point3 at, v;
    float spin;
    for (int i = 0; i < 100; i++) {
        modelGetShadowPos(getModel(), &animation, pos, heading, (int)eRand() % points, &at, &spin, 0, speedScale);
        Point3 off;
        inSphere(this, &off);
        at += off * 10.0f;
        inSphere(this, &v);
        v *= 12.0f;
        P_AddParticle(&udkParticle3, &at, &v, 0.0f);
    }
    float volume = 0.0f;
    int count = modelGetNmShadowPoints(getModel());
    for (int i = 0; i < count; i++) {
        Point3 at;
        float size;
        modelGetShadowPos(getModel(), &animation, pos, heading, i, &at, &size, 0, speedScale);
        volume += size * size * size;
        while (volume > 0.0f) {
            volume -= 1600000000000.0f;
            float spread = size * 0.00001f * 35.35f;
            Point3 from((randf(this) - 0.5f) * spread, (randf(this) - 0.5f) * spread, (randf(this) - 0.5f) * spread);
            from += at;
            Point3 vel;
            inSphere(this, &vel);
            vel *= 12.0f;
            if (bodyOffset != 0.0f) {
                Point3 drift(icos(heading) * bodyOffset, isin(heading) * bodyOffset, 0.0f);
                from += drift;
            }
            P_AddParticle(&udkParticle3, &from, &vel, 0.0f);
        }
    }
}
