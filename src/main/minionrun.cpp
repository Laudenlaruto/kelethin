// Minion::msg_run (main/Minion), on its own.
#include "skillobjects.h"
#include "monsters.h"
#include "light.h"
#include "soul.h"
#include "vec.h"

void *blockAlloc(int size);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
void soundFadeStream(int stream);
void objectAlwaysDraw(GameObject *o);
extern char cutMode;
extern float worldDifficulty;
extern Skill *skills[];

inline void clearList(ListHead *l)
{
    listDestroy(l);
    l->first = 0;
}

// The minion carries a soul (f3C0) that it makes itself (state 14), swings about (13) or throws (15). f3C8 is whom it goes for, f3CC its last
// blow: 6 before it, 17 and 18 to its sides, 19 behind it. State 16 calls down fire. In a cut scene the marks of the animation (0x10 to 0x80)
// make the soul, show it, move it and let it go.
void Minion::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    int adv = creatureAdvanceAnimation(1.0f);
    if (cutMode && (adv & 0x10)) {
        Point3 at, dir;
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &at, &dir, speedScale);
        Soul *s = new (blockAlloc(sizeof(Soul))) Soul(at, heading, 0, this);
        if (s) {
            listOnewayLink(&f3C0, LINKS(s), s);
            signed char mode = s->processing;
            s->processing = 0;
            s->setState(22);
            s->processing = mode;
            s->flags |= 2;
        }
    }
    if (cutMode && (adv & 0x20)) {
        if (f3C0.first) {
            ((Creature *)f3C0.first->object)->flags &= ~2;
            objectAlwaysDraw(((Creature *)f3C0.first->object));
        }
    }
    if (cutMode && (adv & 0x40)) {
        if (f3C0.first) {
            signed char mode = ((Creature *)f3C0.first->object)->processing;
            ((Creature *)f3C0.first->object)->processing = 0;
            ((Creature *)f3C0.first->object)->setState(18);
            ((Creature *)f3C0.first->object)->processing = mode;
        }
    }
    if (cutMode && (adv & 0x80)) {
        if (f3C0.first) {
            signed char mode = ((Creature *)f3C0.first->object)->processing;
            ((Creature *)f3C0.first->object)->processing = 0;
            ((Creature *)f3C0.first->object)->setState(17);
            ((Creature *)f3C0.first->object)->processing = mode;
            clearList(&f3C0);
        }
    }
    slideBack(0.2f);
    updateEnemy();
    if (f3C0.first) {
        Point3 at, dir;
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &at, &dir, speedScale);
        ((Creature *)f3C0.first->object)->pos = at;
        ((Creature *)f3C0.first->object)->heading = heading;
        objectUpdateInGrid(((Creature *)f3C0.first->object));
    }
    switch (state) {
    case 0:
        if (enemies.first)
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemies.first)
            setState(3);
        else if (f100 < stunStart)
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else {
            clearList(&f3C8);
            if (!f3C0.first) {
                if (enemyInZone2(0.0f, 120.0f, heading, 0x7FFF, 0.3f, 0)) {
                    listOnewayLink(&f3C8, LINKS((GameObject *)enemies.first->object), enemies.first->object);
                } else {
                    GameObject *o = alternateEnemyInZone(0.0f, 120.0f, heading, 0x7FFF);
                    if (o)
                        listOnewayLink(&f3C8, LINKS(o), o);
                }
                if (f3C8.first) {
                    if (enemyInZone2(0.0f, 120.0f, heading, 4000, 0.3f, 0))
                        setState(6);
                    else if (f3CC != 17 && enemyInZone2(0.0f, 120.0f, heading + 11000, 7000, 0.3f, 0))
                        setState(17);
                    else if (f3CC != 18 && enemyInZone2(0.0f, 120.0f, heading - 11000, 7000, 0.3f, 0))
                        setState(18);
                    else if (f3CC != 19 && enemyInZone2(0.0f, 120.0f, heading - 24000, 6000, 0.3f, 0))
                        setState(19);
                    else
                        turnToFaceEnemy();
                } else if (f3D4 < stunStart && alternateEnemyInZone(120.0f, 350.0f, heading, 3000)) {
                    setState(16);
                } else {
                    setState(14);
                }
            } else {
                if (enemyInZone2(0.0f, 170.0f, heading, 0x4650, 0.3f, 0)) {
                    listOnewayLink(&f3C8, LINKS((GameObject *)enemies.first->object), enemies.first->object);
                } else {
                    GameObject *o = alternateEnemyInZone(0.0f, 170.0f, heading, 0x4650);
                    if (o)
                        listOnewayLink(&f3C8, LINKS(o), o);
                }
                if (f3C8.first) {
                    setState(13);
                } else if (f3D8 < stunStart) {
                    if (enemyInZone2(275.0f, 500.0f, heading, 2000, 0.3f, 0)) {
                        listOnewayLink(&f3C8, LINKS((GameObject *)enemies.first->object), enemies.first->object);
                    } else {
                        GameObject *o = alternateEnemyInZone(275.0f, 500.0f, heading, 2000);
                        if (o)
                            listOnewayLink(&f3C8, LINKS(o), o);
                    }
                    if (f3C8.first)
                        setState(15);
                    else
                        steerAndRouteToEnemy();
                } else
                    steerAndRouteToEnemy();
            }
        }
        break;
    case 5:
        if (enemies.first) {
            clearList(&f3C8);
            if (!f3C0.first) {
                if (enemyInZone2(0.0f, 120.0f, heading, 0x7FFF, 0.3f, 0)) {
                    listOnewayLink(&f3C8, LINKS((GameObject *)enemies.first->object), enemies.first->object);
                } else {
                    GameObject *o = alternateEnemyInZone(0.0f, 120.0f, heading, 0x7FFF);
                    if (o)
                        listOnewayLink(&f3C8, LINKS(o), o);
                }
                if (f3C8.first) {
                    if (enemyInZone2(0.0f, 120.0f, heading, 4000, 0.3f, 0))
                        setState(6);
                    else if (f3CC != 17 && enemyInZone2(0.0f, 120.0f, heading + 11000, 7000, 0.3f, 0))
                        setState(17);
                    else if (f3CC != 18 && enemyInZone2(0.0f, 120.0f, heading - 11000, 7000, 0.3f, 0))
                        setState(18);
                    else if (f3CC != 19 && enemyInZone2(0.0f, 120.0f, heading - 24000, 6000, 0.3f, 0))
                        setState(19);
                    else
                        turnToFaceEnemy();
                } else if (f3D4 < stunStart && alternateEnemyInZone(120.0f, 350.0f, heading, 3000)) {
                    setState(16);
                } else {
                    setState(14);
                }
            } else {
                if (enemyInZone2(0.0f, 170.0f, heading, 0x4650, 0.3f, 0)) {
                    listOnewayLink(&f3C8, LINKS((GameObject *)enemies.first->object), enemies.first->object);
                } else {
                    GameObject *o = alternateEnemyInZone(0.0f, 170.0f, heading, 0x4650);
                    if (o)
                        listOnewayLink(&f3C8, LINKS(o), o);
                }
                if (f3C8.first) {
                    setState(13);
                } else if (f3D8 < stunStart) {
                    if (enemyInZone2(275.0f, 500.0f, heading, 2000, 0.3f, 0)) {
                        listOnewayLink(&f3C8, LINKS((GameObject *)enemies.first->object), enemies.first->object);
                    } else {
                        GameObject *o = alternateEnemyInZone(275.0f, 500.0f, heading, 2000);
                        if (o)
                            listOnewayLink(&f3C8, LINKS(o), o);
                    }
                    if (f3C8.first)
                        setState(15);
                    else if (bExitStatePersueIdle())
                        setState(3);
                } else if (bExitStatePersueIdle())
                    setState(3);
            }
        } else if (bExitStatePersueIdle()) {
            setState(3);
        }
        break;
    case 14:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (!(animation.status & 0x10))
            setState(3);
        if (adv & 1) {
            Point3 at, dir;
            modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &at, &dir, speedScale);
            Soul *s = new (blockAlloc(sizeof(Soul))) Soul(at, heading, 0, this);
            if (s) {
                listOnewayLink(&f3C0, LINKS(s), s);
                s->setState(16);
            }
        }
        break;
    case 6:
    case 17:
    case 18:
    case 19:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (adv & 1) {
            if (state == 6)
                produceGeneralDamage(0.0f, 120.0f, heading, 4000, statA, statB, statC, 1, 0);
            else if (state == 17)
                produceGeneralDamage(0.0f, 120.0f, heading + 11000, 7000, statA, statB, statC, 0x80001, 0);
            else if (state == 18)
                produceGeneralDamage(0.0f, 120.0f, heading - 11000, 7000, statA, statB, statC, 0x80001, 0);
            else if (state == 19)
                produceGeneralDamage(0.0f, 120.0f, heading - 24000, 6000, statA, statB, statC, 0x80001, 0);
            f3D0 = 1;
        }
        if (!f3D0 && f3C8.first && state != 18 && state != 17 && state != 19)
            turnToFace(0, ((GameObject *)f3C8.first->object)->pos);
        else if (state == 6 && enemyInZone(120.0f, 4000))
            turnToFaceEnemy();
        if (!(animation.status & 8))
            setState(3);
        break;
    case 13:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (adv & 1) {
            produceGeneralDamage(0.0f, 170.0f, heading, 0x4650, statA, statB, statC, 1, 0);
            f3D0 = 1;
            clearList(&f3C0);
        }
        if (!f3D0 && f3C8.first)
            turnToFace(0, ((GameObject *)f3C8.first->object)->pos);
        if (!(animation.status & 8))
            setState(3);
        break;
    case 15:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (adv & 1) {
            f3D0 = 1;
            if (f3C0.first) {
                GameObject *o = alternateEnemyInZone(275.0f, 500.0f, heading, 2000);
                if (o)
                    listOnewayLink(&((Soul *)f3C0.first->object)->prey, LINKS(o), o);
                ((Creature *)f3C0.first->object)->setState(17);
            }
            clearList(&f3C0);
        }
        if (!f3D0 && f3C8.first)
            turnToFace(0, ((GameObject *)f3C8.first->object)->pos);
        if (!(animation.status & 8))
            setState(3);
        break;
    case 16:
        if (adv & 1) {
            int damage = skills[58]->evaluateRampAtRank(0, (int)worldDifficulty, this);
            int radius = skills[58]->evaluateRampAtRank(1, (int)worldDifficulty, this) * 12;
            int frames = skills[58]->evaluateRampAtRank(2, (int)worldDifficulty, this) * 60;
            float speed = skills[58]->evaluateRampAtRank(3, (int)worldDifficulty, this);
            radius = (int)(radius * 1.5f);
            Point3 way;
            way.x = icos(heading) * speed * 2.0f;
            way.y = isin(heading) * speed * 2.0f;
            way.z = 0.0f;
            new (blockAlloc(sizeof(RainOfFireSpell)))
                RainOfFireSpell(Point3(pos.x + icos(heading) * 100.0f, pos.y + isin(heading) * 100.0f, pos.z), frames, radius, damage, this, way,
                                (AnimationHeader *)resources[23].anim);
        }
        if (adv & 2)
            f3D0 = 1;
        if (!f3D0 && f3C8.first)
            turnToFace(0, ((GameObject *)f3C8.first->object)->pos);
        if (!(animation.status & 8))
            setState(3);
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
