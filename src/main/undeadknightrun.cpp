// UndeadKnight::msg_run (main/UndeadKnight), on its own.
#include "gameobject.h"
#include "creature.h"
#include "fx.h"
#include "particle.h"
#include "vec.h"

void soundFadeStream(int stream);
extern ParticleDef udkParticle2;

// The knight strikes in five ways (states 13 to 17), by how near his enemy is. As long as he has no clone (f3C4) he makes one when he can reach
// nobody (state 19): particles fly from him to it, then it is let go. When he is gone his clone may be hurt.
void UndeadKnight::msg_run()
{
    if (hasWeapon)
        fxRunWeapon(&attack, (_modelHeader *)resources[22].anim, &fxState, pos, heading, (_modelHeader *)resources[1].anim, &animation, 0.5f,
                    state == 6 || state == 13, 0, 1.0f, 0);
    if (horse.first)
        objectUpdateInGrid(this);
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(1200);
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.5f);
    updateEnemy();
    if (!horse.first)
        move2(Point3(0.0f, 0.0f, 0.0f));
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
        } else if (enemyInZone(radius + 80.0f, 0x1770)) {
            if ((int)(eRand() % 100) < 65)
                setState(13);
            else
                setState(15);
        } else if (enemyInZone(radius + 120.0f, 0xBB8)) {
            if (frameNm >= f100)
                setState(17);
            else
                steerAndRouteToEnemy();
        } else if (!f3C4.first) {
            setState(19);
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(radius + 40.0f, 0x1770))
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
    case 18:
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 19:
        glow.r2 = -150;
        glow.g2 = -150;
        glow.b2 = -150;
        glow.pad = 0;
        if (f3C4.first) {
            Creature *clone = (Creature *)f3C4.first->object;
            int points = modelGetNmShadowPoints(getModel());
            int clonePoints = modelGetNmShadowPoints(clone->getModel());
            AnimationState *mine;
            Point3 *there;
            Point3 *here;
            AnimationState *his;
            here = &pos;
            his = &clone->animation;
            mine = &animation;
            there = &clone->pos;
            for (int i = 0; i < 75; i++) {
                Point3 from, to, vel;
                modelGetShadowPos(getModel(), mine, *here, heading, (int)eRand() % points, &from, 0, 0, speedScale);
                modelGetShadowPos(clone->getModel(), his, *there, clone->heading, (int)eRand() % clonePoints, &to, 0, 0,
                                  clone->speedScale);
                vel = to - from;
                vel.x *= 0.298997f;
                vel.y *= 0.298997f;
                vel.z *= 0.298997f;
                P_AddParticle(&udkParticle2, &from, &vel, 0.0f);
            }
        }
        if (adv & 1) {
            if (f3C4.first)
                ((GameObject *)f3C4.first->object)->flags &= ~2;
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 20:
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
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        if (f3C4.first)
            ((GameObject *)f3C4.first->object)->flags &= ~2;
        if (animation.status & 0x80) {
            soundFadeStream(0);
            objectRemoveFromRunList(this);
        }
        break;
    default:
        setState(3);
        break;
    }
}
