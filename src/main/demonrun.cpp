// Demon::msg_run (main/Demon), on its own.
#define DEMON_RUN               // its declaration in monsters.h
#include "../ptrint.h"
#include "skillobjects.h"
#include "spells.h"
#include "gameobject.h"
#include "creature.h"
#include "monsters.h"
#include "fx.h"
#include "demon.h"
#include "soul.h"
#include "vec.h"

void *blockAlloc(int size);
void fxRunCreatureFire(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float f0, float f1, float f2,
                       float f3);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
extern float worldDifficulty;
extern Skill *skills[];

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// The demon goes for souls first and drains them (state 13). fD0 says what comes with its blows: 2 the harming touch, now and then (f3C4), 3 a slam, 4 it
// casts from afar (15). A blow may go on to a second (16) and a third (17).
void Demon::msg_run()
{
    if (attackVariant)
        fxRunWeapon(&attack, (_modelHeader *)resources[attackVariant].anim, (fxWeaponState *)pad3C8, pos, heading, (_modelHeader *)resources[1].anim, &animation,
                    0.5f, state == 6, 0, 1.0f, 0);
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    if (!active)
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.2f);
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (f100 < stunStart)
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (typeid(*((GameObject *)enemies.first->object)) == typeid(Soul)) {
            if (enemyInZone(radius + 40.0f, 5000))
                setState(13);
            else if (enemyInZone(radius + 40.0f, 0x7FFF))
                turnToFaceEnemy();
            else
                steerAndRouteToEnemy();
        } else {
            if (enemyInZone(radius + 40.0f, 5000)) {
                if (eRand() % 5 == 0)
                    setState(14);
                else
                    setState(6);
            } else if (enemyInZone(radius + 40.0f, 0x7FFF)) {
                turnToFaceEnemy();
            } else if ((ptrint)fD0 == 4 && enemyInZone2(0.0f, 400.0f, heading, 5000, 0.0f, 1)) {
                setState(15);
            } else if (objectIsCrowded(((GameObject *)enemies.first->object), 400.0f, radius * 3.0f, 0)) {
                f100 = stunStart + eRand() % 240 + 240;
                setState(5);
            } else {
                steerAndRouteToEnemy();
            }
        }
        break;
    case 5:
        if ((ptrint)fD0 == 4 && enemyInZone2(0.0f, 400.0f, heading, 5000, 0.0f, 1)) {
            setState(15);
        } else if (enemyInZone(radius + 50.0f, 5000)) {
            if (eRand() % 5 == 0)
                setState(14);
            else
                setState(6);
        } else if (bExitStatePersueIdle()) {
            if (f100 < stunStart)
                setState(3);
            else if (enemies.first && !objectIsCrowded(((GameObject *)enemies.first->object), 400.0f, radius * 3.0f, 1))
                setState(3);
        }
        break;
    case 6:
    case 16:
    case 17:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1) {
                int more = 0;
                int least = statA;
                int most = statB;
                switch ((ptrint)fD0) {
                case 2:
                    if (frameNm > f3C4) {
                        f3C4 = frameNm + skills[42]->evaluateCreatureRampAtRank(1, (int)worldDifficulty) * 60;
                        addSpell(new (blockAlloc(sizeof(SpellHarmTouch))) SpellHarmTouch((int)worldDifficulty, this, skills[42]));
                        SpellHarmTouch *touch = (SpellHarmTouch *)checkIfSpellIsRunning(typeid(SpellHarmTouch));
                        if (touch) {
                            more = 0x40000;
                            touch->attack(((GameObject *)enemies.first->object), &least, &most);
                        }
                    }
                    break;
                case 3:
                    if (randf(this) < 0.5f) {
                        creatureSlamEffect((Creature *)enemies.first->object, 1);
                        least *= 2;
                        most *= 2;
                    }
                    break;
                }
                if (state == 17)
                    more |= 0x80000;
                produceMeleeDamage(36.0f, least, most, statC, more | 8, &attack);
            }
            turnToFaceEnemy();
        }
        if (!(animation.status & 8)) {
            setState(3);
        } else if (adv & 2) {
            unsigned short enough = eRand() & 1;
            if (!enough && enemyInZone(radius + 40.0f, 5000)) {
                if (state == 6)
                    setState(16);
                else if (state == 16)
                    setState(17);
            }
        }
        break;
    case 15:
        if (enemies.first) {
            Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
            findEnemyLeadPosition(400.0f, &target);
            if (adv & 1) {
                int spell = eRand() & 1;
                switch (spell) {
                case 0: {
                    attack.pad10[0] = 0xFF;
                    attack.pad10[1] = 0x80;
                    attack.pad10[2] = 0;
                    attack.pad10[3] = 0x32;
                    attack.pad18[0] = 0xFF;
                    attack.pad18[1] = 0x80;
                    attack.pad18[2] = 0;
                    attack.pad18[3] = 0x64;
                    int least = skills[57]->evaluateRampAtRank(0, (int)worldDifficulty, this);
                    int most = least + (int)(least * 0.2f * randf(this));
                    int count = skills[57]->evaluateRampAtRank(1, (int)worldDifficulty, this);
                    int reach = skills[57]->evaluateRampAtRank(2, (int)worldDifficulty, this) * 12;
                    float speed = skills[57]->evaluateRampAtRank(3, (int)worldDifficulty, this);
                    short yaw = creatureFindLeadYaw(((GameObject *)enemies.first->object), speed);
                    Point3 way;
                    way.x = icos(yaw) * speed;
                    way.y = isin(yaw) * speed;
                    way.z = 0.0f;
                    new (blockAlloc(sizeof(Sparks))) Sparks(pos + Point3(0.0f, 0.0f, height * 0.5f), way, this, 0, 0, least, most, count, reach);
                    break;
                }
                case 1:
                    attack.pad10[0] = 0xFF;
                    attack.pad10[1] = 0x80;
                    attack.pad10[2] = 0;
                    attack.pad10[3] = 0x32;
                    attack.pad18[0] = 0xFF;
                    attack.pad18[1] = 0x80;
                    attack.pad18[2] = 0;
                    attack.pad18[3] = 0x64;
                    new (blockAlloc(sizeof(FireStorm))) FireStorm((int)worldDifficulty, this, target + Point3(0.0f, 0.0f, 6.0f), skills[7]);
                    break;
                }
            }
            turnToFace(0, target);
        }
        if (f100 < stunStart)
            setState(3);
        else if (enemyInZone(radius + 40.0f, 5000))
            setState(6);
        break;
    case 13:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first && typeid(*((GameObject *)enemies.first->object)) == typeid(Soul)
            && enemyInZone(radius + 40.0f, 5000)) {
            if (adv & 1)
                ((GameObject *)enemies.first->object)->msg_hurt(statB, this, 0);
            turnToFaceEnemy();
            if (((Creature *)enemies.first->object)->hitPoints <= 0.0f)
                setState(3);
        } else {
            setState(3);
            animAddOneShot(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 0.1f, 0x20);
        }
        break;
    case 14:
        if (f100 < stunStart)
            setState(3);
        break;
    case 8:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (!(animation.status & 0x10))
            setState(0);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        move2(Point3(0.0f, 0.0f, 0.0f));
        fxRunCreatureFire((_modelHeader *)resources[1].anim, &animation, pos, heading, &fx, 1.0f, speedScale, bodyOffset, (unsigned char)c28);
        if (attackVariant && f100 + 60 < stunStart) {
            dropWeapon();
            flags |= 2;
            flags64 |= 0x20000000000LL;
        }
        if (f100 + 75.0f < stunStart)
            objectAddToDeleteList(this);
        break;
    }
}
