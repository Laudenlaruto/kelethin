// MummyKing::msg_run (main/MummyKing), on its own.
#include "gameobject.h"
#include "creature.h"
#include "monsters.h"
#include "fx.h"
#include "net.h"
#include "player.h"
#include "vec.h"

void *blockAlloc(int size);
void soundFadeStream(int stream);
Point3 objectFindEmptySpot(Point3 near, int radius, int step, char *found);
void RandomTeleportSpell(GameObject *obj, Point3 *lookAt, float dist);
extern float worldDifficulty;

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// Gives what an attack does besides: the power of a skill at this difficulty and up to a fifth more, in the slot that holds `type` or a free one; false when there
// is none.
inline bool addHarm(item::description *d, int type, Skill *skill, GameObject *who)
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
            return true;
        }
    }
    return false;
}

inline float distanceSquared(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// The king strikes (states 6 and 13; the second blow is of fire or cold by turns, f488), sends a snake to every player (15), calls up a mummy for each
// player and a shaman, one every second (16), and vanishes to come back elsewhere (17).
void MummyKing::msg_run()
{
    if (!(flags64 & 0x4000000))
        showName = 0;
    else if (!showName)
        showName = findTagString("ShowName", 0);
    if (weapon)
        fxRunWeapon(&attack, (_modelHeader *)resources[weapon].anim, (fxWeaponState *)pad3C4, pos, heading, (_modelHeader *)resources[1].anim, &animation, 0.5f,
                    state == 6 || state == 13 || state == 16 || state == 15, 0, 1.0f, 0);
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.2f);
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        break;
    case 1:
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
        } else if (f450 < stunStart && bSpawnMummy()) {
            setState(16);
        } else if (enemyInZone(radius + 50.0f, 4000)) {
            if (f480 < stunStart) {
                setState(17);
            } else {
                unsigned short other = eRand() & 1;
                if (other)
                    setState(6);
                else
                    setState(13);
            }
        } else if (alternateEnemyInZone(0.0f, radius + 50.0f, heading, 6000)) {
            if (f480 < stunStart) {
                setState(17);
            } else {
                unsigned short other = eRand() & 1;
                if (other)
                    setState(6);
                else
                    setState(13);
            }
        } else if (bSpawnSnake()) {
            setState(15);
        } else if (bSpawnMummy()) {
            setState(16);
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (f450 < stunStart && bSpawnMummy()) {
            setState(16);
        } else if (enemyInZone(radius + 50.0f, 4000)) {
            unsigned short other = eRand() & 1;
            if (other)
                setState(6);
            else
                setState(13);
        } else if (alternateEnemyInZone(0.0f, radius + 50.0f, heading, 6000)) {
            unsigned short other = eRand() & 1;
            if (other)
                setState(6);
            else
                setState(13);
        } else if (bSpawnSnake()) {
            setState(15);
        } else if (bSpawnMummy()) {
            setState(16);
        } else if (bExitStatePersueIdle()) {
            setState(3);
        }
        break;
    case 6:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1) {
                if ((eRand() & 3) == 0)
                    produceGeneralDamage(0.0f, radius + 50.0f, heading, 6000, statA, statB, statC, 0x80001, 0);
                else
                    produceGeneralDamage(0.0f, radius + 50.0f, heading, 6000, statA, statB, statC, 0x40001, 0);
            }
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 13:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (f488) {
                attack.pad10[0] = 0;
                attack.pad10[1] = 0xFF;
                attack.pad10[2] = 0;
                attack.pad10[3] = 0x32;
            } else {
                attack.pad10[0] = 0xFF;
                attack.pad10[1] = 0xFF;
                attack.pad10[2] = 0;
                attack.pad10[3] = 0x32;
            }
            if (adv & 1) {
                item::description d;
                if (f488)
                    addHarm(&d, 23, (Skill *)skills[26], this);
                else
                    addHarm(&d, 38, (Skill *)skills[25], this);
                produceGeneralDamage(0.0f, radius + 50.0f, heading, 6000, statA, statB, statC, 1, &d);
            }
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 14:
        if (f100 < stunStart)
            setState(3);
        break;
    case 15:
        attack.pad10[0] = 0;
        attack.pad10[1] = 0xFF;
        attack.pad10[2] = 0;
        attack.pad10[3] = 0x32;
        attack.pad18[0] = 0;
        attack.pad18[1] = 0xFF;
        attack.pad18[2] = 0;
        attack.pad18[3] = 0x64;
        if (adv & 1) {
            Point3 at = pos;
            at.x += icos(-2000) * 24.0f;
            at.y += isin(-2000) * 24.0f;
            at.z += 48.0f;
            for (int i = 0; i < nmPlayers; i++) {
                if (!f470[i].first && player[i].creature && !(player[i].creature->flags & 8)) {
                    MummySnake *s = new (blockAlloc(sizeof(MummySnake)))
                        MummySnake(at, heading, this, player[i].creature, (AnimationHeader *)resources[17].anim);
                    if (s)
                        listOnewayLink(&f470[i], LINKS(s), s);
                    soundPlaySequence((AnimationHeader *)resources[16].anim, this, 1.0f);
                }
            }
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 16: {
        char found;
        if (f468 < nmPlayers && f100 < stunStart - f468 * 60) {
            if (!f454[f468].first) {
                char *kind;
                float third = maxHitPoints * 0.33333333f;
                if (hitPoints > maxHitPoints - third)
                    kind = "mummydesertsoldier";
                else if (hitPoints > maxHitPoints - (third + third))
                    kind = "mummytemplesoldier";
                else
                    kind = "mummyelitesoldier";
                found = 0;
                Point3 spot = objectFindEmptySpot(pos, 200, 15, &found);
                if (!found)
                    spot = Point3(pos.x + icos(heading) * 50.0f, pos.y + isin(heading) * 50.0f, pos.z);
                SpawnMummy *m = new (blockAlloc(sizeof(SpawnMummy))) SpawnMummy(spot, kind, this);
                if (m)
                    listOnewayLink(&f454[f468], LINKS(m), m);
                soundPlaySequence((AnimationHeader *)resources[18].anim, this, 1.0f);
            }
            f468++;
        }
        if (f468 == nmPlayers && f100 < stunStart - f468 * 60) {
            if (!f464.first) {
                char *kind;
                float third = maxHitPoints * 0.33333333f;
                if (hitPoints > maxHitPoints - third)
                    kind = "mummydesertshaman";
                else if (hitPoints > maxHitPoints - (third + third))
                    kind = "mummytempleshaman";
                else
                    kind = "mummyeliteshaman";
                found = 0;
                Point3 spot = objectFindEmptySpot(pos, 200, 15, &found);
                if (!found)
                    spot = Point3(pos.x + icos(heading) * 50.0f, pos.y + isin(heading) * 50.0f, pos.z);
                SpawnMummy *m = new (blockAlloc(sizeof(SpawnMummy))) SpawnMummy(spot, kind, this);
                if (m)
                    listOnewayLink(&f464, LINKS(m), m);
                soundPlaySequence((AnimationHeader *)resources[18].anim, this, 1.0f);
            }
            f468++;
        }
        if (f468 > nmPlayers && f100 < stunStart - f468 * 60)
            setState(3);
        break;
    }
    case 17:
        if (!f484) {
            if (stunStart - f100 > 47.999997f) {
                flags |= 3;
                flags64 |= 0x20000000000LL;
                flags64 |= 0x800;
                soundPlaySequence((AnimationHeader *)resources[19].anim, this, 1.0f);
                if (distanceSquared(pos, home) > homeRadius * homeRadius) {
                    pos = home;
                    objectUpdateInGrid(this);
                } else if (enemies.first) {
                    RandomTeleportSpell(this, &((GameObject *)enemies.first->object)->pos, 400.0f);
                } else {
                    RandomTeleportSpell(this, 0, 400.0f);
                }
                new (blockAlloc(sizeof(DustDevil))) DustDevil(pos);
                f484 = 1;
                f100 = stunStart;
            }
        } else {
            if (stunStart - f100 > 120.0f) {
                flags &= ~3;
                flags64 &= ~0x20000000800LL;
                setState(3);
            } else if (stunStart - f100 > 47.999997f) {
                flags &= ~3;
                flags64 &= ~0x20000000800LL;
            }
        }
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(0);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80) {
            soundFadeStream(0);
            objectRemoveFromRunList(this);
        }
        break;
    }
}
