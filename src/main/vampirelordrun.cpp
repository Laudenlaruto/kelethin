// VampireLord::msg_run (main/VampireLord), on its own.
#include "skillbase.h"
#include "gameobject.h"
#include "creature.h"
#include "animationstate.h"
#include "fx.h"
#include "insphere.h"
#include "monsters.h"
#include "vec.h"

void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
extern "C" char *strcpy(char *dst, const char *src);
void soundFadeStream(int stream);
void makeExplosion(Point3 at, float size);
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
extern ParticleDef smokeParticle asm("smokeParticle_007D7F20");
extern char cutMode;
extern char bossMeterName[];
extern int bossMeterCurrent;
extern char *batParams[2];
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

// Gives what an attack does besides: twice the power of a skill at this difficulty and up to a fifth more, in the slot that holds `type` or a free one; false when there
// is none.
inline bool addHarm(item::description *d, int type, Skill *skill, GameObject *who)
{
    int least = skill->evaluateCreatureRampAtRank(0, (int)worldDifficulty) * 2;
    int most = least + (int)(least * 0.2f * randf(who));
    int seconds = 0;
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == -1 || d->attributes[i].type == type) {
            item::attribute *a = &d->attributes[i];
            d->attributes[i].type = type;
            d->attributes[i].value = least;
            d->attributes[i].v1 = most;
            a->v2 = seconds;
            return true;
        }
    }
    return false;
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

// Moves the animation on, faster while he runs and in his rage.
inline int advance(Creature *c, float dt) { return c->creatureAdvanceAnimation(dt); }

// Draws his weapon or puts it away.
inline void setDrawn(VampireLord *v, bool drawn)
{
    v->chunkSet = drawn ? 3 : 0;
    v->f3C0 = drawn;
}

// Byte-identical, but only with advance() above, which does nothing but pass its call on: without it two of the three calls are merged.
// The vampire. Smoke comes off him while f3C8 is set: he turns into bats to flee (7), or for good (10), flies up (18) and falls on his enemy (19), whom he
// then holds (f3CC) and drinks from; so too after the leap (13). With his weapon drawn (f3C0, state 21 changes it) he strikes (14 to 17), for f3D4 blows
// in a row when he is in a rage.
// Accepted by the project's owner, 2026-12-28.
void VampireLord::msg_run()
{
    if (f3C0)
        fxRunWeapon(&attack, (_modelHeader *)resources[21].anim, &fxState, pos, heading, (_modelHeader *)resources[1].anim, &animation, 0.5f, state >= 14 && state <= 17, 0,
                    1.0f, 0);
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    if (f3FC) {
        if (f3F8 >= stunStart)
            return;
        setState(21);
        f3FC = false;
    }
    int adv;
    if (state == 3)
        adv = advance(this, 2.0f);
    else if (f3D4)
        adv = advance(this, 1.5f);
    else
        adv = advance(this, 1.0f);
    slideBack(0.5f);
    if (cutMode && (adv & 0x80)) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_fire_hit.anm"), this, 1.0f);
        Point3 at(pos.x, pos.y, pos.z + 1.0f);
        floorAdd(at, eRand(), 48.0f, 9, 0);
        flags |= 0xA;
        objectRemoveFromRunList(this);
    }
    updateEnemy();
    if (f3D4) {
        attack.pad18[0] = 0xBE;
        attack.pad18[1] = 0;
        attack.pad18[2] = 0;
        attack.pad18[3] = 0;
    }
    if (f3C8) {
        int points = modelGetNmShadowPoints(getModel());
        for (int i = 0; i < 16; i++) {
            int n = (int)eRand() % points;
            Point3 at;
            float spin;
            modelGetShadowPos(getModel(), &animation, pos, heading, n, &at, &spin, 0, speedScale);
            Point3 v;
            inSphere(this, &v);
            v *= 5.61f;
            P_AddParticle(&smokeParticle, &at, &v, 0.0f);
        }
    }
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x4650))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x4650))
            setState(3);
        else
            smartWander();
        break;
    case 7:
        f3E4 = pos;
        if (adv & 1)
            f3C8 = true;
        if (adv & 2) {
            f3C8 = false;
            convertToBat();
            for (int i = 0; i < 6; i++) {
                Point3 at;
                inSphere(this, &at);
                at *= 12.0f;
                at += pos;
                at.z += 24.0f;
                new (blockAlloc(sizeof(Critter))) Critter("bat", at, heading + eRand(), batParams);
            }
        }
        if (f100 > stunStart && enemies.first) {
            flee2(((GameObject *)enemies.first->object));
        } else {
            convertToLord();
            setState(3);
        }
        break;
    case 21:
        if (adv & 1)
            f3C8 = true;
        if (f100 < stunStart) {
            f3C8 = false;
            if (f3C0)
                setDrawn(this, false);
            else
                setDrawn(this, true);
            activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
            setState(3);
        }
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else {
            f3E4 = pos;
            if (f3C0) {
                if (f3DC < stunStart)
                    f3D4 = (eRand() & 3) + 4;
                else
                    f3D4 = 0;
                if (enemyInZone(radius + 55.0f, 28000)) {
                    f3D8 = stunStart + f3D4 * 60;
                    setState(20);
                } else if (enemyInZone(radius + 75.0f, 7000)) {
                    setState(16);
                } else if (enemyInZone(radius + 100.0f, 3500)) {
                    setState(17);
                } else if (enemyInZone(radius + 55.0f, 0x7FFF)) {
                    turnToFaceEnemy();
                } else {
                    steerAndRouteToEnemy();
                }
            } else {
                if (enemyInZone(radius + 55.0f, 28000)) {
                    if (f100 > stunStart)
                        setState(7);
                    else
                        setState(18);
                } else if (enemyInZone(radius + 200.0f, 3500)) {
                    setState(13);
                } else {
                    steerAndRouteToEnemy();
                }
            }
        }
        break;
    case 5:
        if (bExitStatePersueIdle())
            setState(3);
        break;
    case 18:
        if (enemies.first) {
            f3E4.x = pos.x;
            f3E4.y = pos.y;
            f3E4.z += 6.0f;
            if (adv & 1) {
                f3E4 = pos;
                f3E4.z += 50.02115f;
                f3C8 = true;
                flags |= 5;
            }
            if (adv & 2) {
                f3C8 = false;
                flags |= 2;
            }
            moveSpeed = 150.0f;
            steerAndRouteToEnemy();
            moveSpeed = 0.0f;
        }
        if (f100 < stunStart)
            setState(19);
        break;
    case 19:
        if (enemies.first) {
            f3E4.x = pos.x;
            f3E4.y = pos.y;
            f3E4.z -= 7.92901f;
            if (adv & 4) {
                f3C8 = true;
                f3E4 = pos;
                f3E4.z += 210.28f;
            }
            if (adv & 8)
                flags &= ~2;
            if (adv & 1) {
                flags &= ~5;
                f3C8 = false;
                f3CC = true;
                produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
            } else if (adv & 2) {
                f3CC = false;
                item::description d;
                addHarm(&d, 22, skills[14], this);
                if (produceMeleeDamage(36.0f, statA, statB, statC, 8, &d)) {
                    hitPoints += maxHitPoints * 0.08f;
                    if (hitPoints > maxHitPoints)
                        hitPoints = maxHitPoints;
                    strcpy(bossMeterName, "VampireLord");
                    bossMeterCurrent = (int)hitPoints;
                }
            }
            if (!f3CC) {
                heading = iatan2(((GameObject *)enemies.first->object)->pos.y - pos.y, ((GameObject *)enemies.first->object)->pos.x - pos.x);
                moveSpeed = 150.0f;
                steerAndRouteToEnemy();
                moveSpeed = 0.0f;
            } else {
                Point3 at(pos.x + (((GameObject *)enemies.first->object)->radius + radius) * icos(heading), pos.y + (((GameObject *)enemies.first->object)->radius + radius) * isin(heading), pos.z);
                ((Creature *)enemies.first->object)->slideSpeed = distance2(((Creature *)enemies.first->object)->pos, at) * 15.0f;
                ((Creature *)enemies.first->object)->hurtDir = iatan2(((Creature *)enemies.first->object)->pos.y - at.y, ((Creature *)enemies.first->object)->pos.x - at.x) - 0x7FFF;
            }
        }
        if (!(animation.status & 0x20)) {
            f3D0 = 300;
            f3CC = false;
            setState(3);
        }
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 20:
        if (enemies.first) {
            if (f3C0) {
                attack.pad10[0] = 0xBE;
                attack.pad10[1] = 0;
                attack.pad10[2] = 0;
                attack.pad10[3] = 0x1E;
                turnToFaceEnemy();
                if (f3D8 < stunStart) {
                    if (enemyInZone(radius + 55.0f, 28000)) {
                        if ((int)(eRand() % 100) < 50)
                            setState(14);
                        else
                            setState(15);
                    } else if (enemyInZone(radius + 75.0f, 7000)) {
                        if ((int)(eRand() % 100) < 65)
                            setState(16);
                        else
                            setState(15);
                    } else {
                        setState(3);
                    }
                }
            }
        } else if (!(animation.status & 8)) {
            setState(3);
        }
        break;
    case 13:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            float far = distance2(pos, ((GameObject *)enemies.first->object)->pos);
            if (far < 48.0f && f3E0 < 50.0f) {
                float skip = 50.0f - f3E0;
                adv = stepAnimation(this, skip);
                vel = Point2(0.0f, 0.0f);
                turnRate = 0;
                f3E0 += skip;
            } else {
                // (Creature::creatureAdvanceAnimation, with the time kept)
                float dt = 1.0f;
                if (slowPct > 0 && slowPct <= 60) {
                    dt = (60 - slowPct) * 0.016666666f;
                    adv = stepAnimation(this, dt);
                } else {
                    adv = stepAnimation(this, dt);
                }
                f3E0 += dt;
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
            slideBack(0.5f);
            if (animation.status & 8)
                turnToFaceEnemy();
            if (adv & 1) {
                f3CC = true;
                produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
            } else if (adv & 2) {
                f3CC = false;
                item::description d;
                addHarm(&d, 22, skills[14], this);
                if (produceMeleeDamage(36.0f, statA, statB, statC, 8, &d)) {
                    hitPoints += maxHitPoints * 0.08f;
                    if (hitPoints > maxHitPoints)
                        hitPoints = maxHitPoints;
                    strcpy(bossMeterName, "VampireLord");
                    bossMeterCurrent = (int)hitPoints;
                }
            }
            if (enemies.first && f3CC) {
                Point3 from = pos;
                from.x -= icos(heading) * 12.0f;
                from.y -= isin(heading) * 12.0f;
                Point3 at(from.x + (((GameObject *)enemies.first->object)->radius + radius) * icos(heading), from.y + (((GameObject *)enemies.first->object)->radius + radius) * isin(heading), pos.z);
                ((Creature *)enemies.first->object)->slideSpeed = distance2(((Creature *)enemies.first->object)->pos, at) * 15.0f;
                ((Creature *)enemies.first->object)->hurtDir = iatan2(((Creature *)enemies.first->object)->pos.y - at.y, ((Creature *)enemies.first->object)->pos.x - at.x) - 0x7FFF;
            }
        }
        if (!(animation.status & 8)) {
            f3D0 = 300;
            f3CC = false;
            setState(3);
        }
        break;
    case 14:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
            if (f3D4 && (adv & 2)) {
                if (enemyInZone(radius + 55.0f, 28000)) {
                    if ((int)(eRand() % 100) < 50)
                        setState(15);
                    else
                        setState(16);
                } else if (enemyInZone(radius + 75.0f, 7000)) {
                    setState(16);
                } else if (enemyInZone(radius + 100.0f, 3500)) {
                    setState(17);
                } else {
                    setState(3);
                }
            } else if (!(animation.status & 8)) {
                setState(3);
            }
        } else if (!(animation.status & 8)) {
            setState(3);
        }
        break;
    case 15:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
            if (f3D4 && (adv & 2)) {
                if (enemyInZone(radius + 55.0f, 28000)) {
                    if ((int)(eRand() % 100) < 50)
                        setState(14);
                    else
                        setState(16);
                } else if (enemyInZone(radius + 75.0f, 7000)) {
                    setState(16);
                } else if (enemyInZone(radius + 100.0f, 3500)) {
                    setState(17);
                } else {
                    setState(3);
                }
            } else if (!(animation.status & 8)) {
                setState(3);
            }
        } else if (!(animation.status & 8)) {
            setState(3);
        }
        break;
    case 16:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
            if (f3D4 && (adv & 2)) {
                if (enemyInZone(radius + 55.0f, 28000)) {
                    if ((int)(eRand() % 100) < 50)
                        setState(14);
                    else
                        setState(15);
                } else if (enemyInZone(radius + 75.0f, 7000)) {
                    setState(16);
                } else if (enemyInZone(radius + 100.0f, 3500)) {
                    setState(17);
                } else {
                    setState(3);
                }
            } else if (!(animation.status & 8)) {
                setState(3);
            }
        } else if (!(animation.status & 8)) {
            setState(3);
        }
        break;
    case 17:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            float far = distance2(pos, ((GameObject *)enemies.first->object)->pos);
            if (far < 24.0f && f3E0 < 43.00042f) {
                float skip = 43.00042f - f3E0;
                adv = stepAnimation(this, skip);
                vel = Point2(0.0f, 0.0f);
                turnRate = 0;
                f3E0 += skip;
            } else {
                // (Creature::creatureAdvanceAnimation, with the time kept)
                float dt = 1.0f;
                if (slowPct > 0 && slowPct <= 60) {
                    dt = (60 - slowPct) * 0.016666666f;
                    adv = stepAnimation(this, dt);
                } else {
                    adv = stepAnimation(this, dt);
                }
                f3E0 += dt;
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
            slideBack(0.5f);
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 0x80008, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
            if (!(animation.status & 8)) {
                if (f3D4) {
                    if (enemyInZone(radius + 55.0f, 28000)) {
                        if ((int)(eRand() % 100) < 50)
                            setState(14);
                        else
                            setState(15);
                    } else if (enemyInZone(radius + 75.0f, 7000)) {
                        setState(16);
                    } else if (enemyInZone(radius + 100.0f, 3500)) {
                        setState(17);
                    } else {
                        setState(3);
                    }
                } else {
                    setState(3);
                }
            }
        } else {
            creatureAdvanceAnimation(1.0f);
            slideBack(0.5f);
            if (!(animation.status & 8))
                setState(3);
        }
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 10:
        f3E4 = pos;
        if (adv & 1)
            f3C8 = true;
        if (adv & 2) {
            f3C8 = false;
            convertToBat();
            for (int i = 0; i < 6; i++) {
                Point3 at;
                inSphere(this, &at);
                at *= 12.0f;
                at += pos;
                at.z += 24.0f;
                new (blockAlloc(sizeof(Critter))) Critter("bat", at, heading + eRand(), batParams);
            }
        }
        if (f100 > stunStart && enemies.first) {
            flee2(((GameObject *)enemies.first->object));
        } else {
            soundFadeStream(0);
            objectAddToDeleteList(this);
        }
        break;
    case 22:
        if (adv & 1)
            f3C8 = true;
        if (stunStart - f400 > 119.99981f || !cutMode) {
            ListNode *n = f404.first;
            while (n) {
                GameObject *o = (GameObject *)n->object;
                n = n->next;
                objectAddToDeleteList(o);
            }
            f3C8 = false;
            objectUpdateInGrid(this);
            processing &= ~8;
            makeExplosion(pos, 4.0f);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_explarrow_hit.anm"), this, 1.0f);
            state = 0;
            f100 = stunStart + eRand() % 90 + 90;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        }
        break;
    }
}
