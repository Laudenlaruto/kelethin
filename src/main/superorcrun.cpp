// SuperOrc::msg_run (main/Orc), on its own.
#include "monsters.h"
#include "animationstate.h"
#include "vec.h"

// In the plane.
inline float distance2(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

inline Point2 &operator*=(Point2 &v, float s)
{
    v.x *= s;
    v.y *= s;
    return v;
}

// Moves the animation on by dt; returns the marks that it passes.
inline int stepAnimation(Creature *c, float dt)
{
    return animAdvanceAnimationTime(&c->animation, dt, &c->pos, &c->vel, &c->turnRate);
}

// The colour of the blow, twice.
inline void setColour(SuperOrc *o)
{
    o->attack.pad18[0] = o->attack.pad10[0] = 0x6E;
    o->attack.pad18[1] = o->attack.pad10[1] = 0xB7;
    o->attack.pad18[2] = o->attack.pad10[2] = 0xFF;
    o->attack.pad18[3] = o->attack.pad10[3] = 0x64;
}

// He strikes once (state 6), three times (14) or twice (16), or leaps (13) and lands on his enemy: the slam. The leap runs its animation here
// (f3C0 is how far it is), because it jumps to the landing when the enemy is near already.
void SuperOrc::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    int adv = 0;
    if (state != 13) {
        adv = creatureAdvanceAnimation(1.0f);
        slideBack(0.4f);
        move2(Point3(0.0f, 0.0f, 0.0f));
    }
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(3);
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
        } else if (enemyInZone(radius + 50.0f, 11000)) {
            if ((int)(eRand() % 100) < 65)
                setState(6);
            else
                setState(14);
        } else if (enemyInZone(radius + 90.0f, 5500)) {
            if ((int)(eRand() % 100) < 65)
                setState(16);
            else
                setState(6);
        } else if (enemyInZone(radius + 70.0f, 22000)) {
            if ((int)(eRand() % 100) < 65)
                setState(14);
            else
                setState(6);
        } else if (enemyInZone(radius + 220.0f, 3000) && frameNm >= f3C8) {
            setState(13);
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemies.first && enemyInZone(radius + 50.0f, 11000))
            setState(6);
        else if (enemies.first && enemyInZone(radius + 70.0f, 22000))
            setState(14);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1) {
                setColour(this);
                if ((int)(eRand() % 100) < 50)
                    produceMeleeDamage(50.0f, statA, statB, statC, 0x40008, 0);
                else
                    produceMeleeDamage(50.0f, statA, statB, statC, 8, 0);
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
                setColour(this);
                if ((int)(eRand() % 100) < 40)
                    produceMeleeDamage(70.0f, statA, statB, statC, 0x40008, 0);
                else
                    produceMeleeDamage(70.0f, statA, statB, statC, 8, 0);
            }
            if (adv & 2) {
                setColour(this);
                if ((int)(eRand() % 100) < 40)
                    produceMeleeDamage(70.0f, statA, statB, statC, 0x40008, 0);
                else
                    produceMeleeDamage(70.0f, statA, statB, statC, 8, 0);
            }
            if (adv & 4) {
                setColour(this);
                if ((int)(eRand() % 100) < 40)
                    produceMeleeDamage(70.0f, statA, statB, statC, 0x40008, 0);
                else
                    produceMeleeDamage(70.0f, statA, statB, statC, 8, 0);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 13:
        if (enemies.first) {
            float far = distance2(pos, ((GameObject *)enemies.first->object)->pos);
            f3C8 = frameNm + 180;
            if (far < 36.0f && f3C0 < 55.0f) {
                float skip = 55.0f - f3C0;
                adv = stepAnimation(this, skip);
                vel = Point2(0.0f, 0.0f);
                turnRate = 0;
                f3C0 += skip;
            } else {
                // (Creature::creatureAdvanceAnimation, with the time kept)
                float dt = 1.0f;
                if (slowPct > 0 && slowPct <= 60) {
                    dt = (60 - slowPct) * 0.016666666f;
                    adv = stepAnimation(this, dt);
                } else {
                    adv = stepAnimation(this, dt);
                }
                f3C0 += dt;
                vel *= speedScale;
                float c = icos(heading - 0x4000);
                float s = isin(heading - 0x4000);
                float x = vel.x;
                float y = vel.y;
                vel.x = -x * c + y * s;
                vel.y = -x * s - y * c;
                if ((unsigned char)(slowPct - 1) < 60) {
                    float k = (float)(60 - slowPct) * 0.016666666f;
                    vel *= k;
                    turnRate *= (short)((60 - slowPct) * 0.016666666f);
                }
            }
            slideBack(0.4f);
            move2(Point3(0.0f, 0.0f, 0.0f));
            if ((adv & 1) && far < 50.0f) {
                int least = statA;
                int most = statB;
                least *= 2;
                most *= 2;
                superorcSlamEffect((Creature *)enemies.first->object, 1);
                setColour(this);
                if (f3C4)
                    produceMeleeDamage(50.0f, least, most, statC, 0x100048, 0);
                else
                    produceMeleeDamage(50.0f, least, most, statC, 0x80008, 0);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        } else {
            creatureAdvanceAnimation(1.0f);
            slideBack(0.4f);
            move2(Point3(0.0f, 0.0f, 0.0f));
        }
        if (!(animation.status & 8)) {
            if (f3C4 && eRand() % 100 < 30)
                setState(15);
            else
                setState(3);
        }
        break;
    case 15:
        if (enemies.first && (animation.status & 8))
            turnToFaceEnemy();
        if (!(animation.status & 8))
            setState(3);
        break;
    case 16:
        if (enemies.first) {
            if (adv & 1) {
                setColour(this);
                if ((int)(eRand() % 100) < 40)
                    produceMeleeDamage(90.0f, statA, statB, statC, 0x40008, 0);
                else
                    produceMeleeDamage(90.0f, statA, statB, statC, 8, 0);
            }
            if (adv & 2) {
                setColour(this);
                if ((int)(eRand() % 100) < 40)
                    produceMeleeDamage(90.0f, statA, statB, statC, 0x40008, 0);
                else
                    produceMeleeDamage(90.0f, statA, statB, statC, 8, 0);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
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
        break;
    }
}
