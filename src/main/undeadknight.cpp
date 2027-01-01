// Unit main/UndeadKnight.
#include "creature.h"
#include "list.h"
#include "vec.h"

// Links the knight to its horse (the list at 0x3C0, one way) and sets bit 0 of its flags.
void UndeadKnight::setHorse(Nightmare *horse)
{
    ListHead *list = &this->horse;
    listDestroy(list);
    listOnewayLink(list, LINKS(horse), horse);
    flags |= 1;
}

void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);
void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws the knight, moved back by the offset of attachment 9 while it rides, then its weapon and its shield.
void UndeadKnight::msg_draw()
{
    _drawRecord *rec;
    if (horse.first) {
        Point3 held;
        Point3 offset;
        char dir[0x20];
        Point3 *off = &offset;
        Point3 *p = &pos;
        *p = held;
        heading = 0;
        Point3 origin(0.0f, 0.0f, 0.0f);
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, origin, 0, (AnimationState *)&animation, 9,
                                  off, (Point3 *)dir, speedScale);
        p->x -= off->x;
        p->y -= off->y;
        p->z -= off->z;
        rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    } else {
        rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    }
    if (hasWeapon)
        modelDrawAttachment((_modelHeader *)resources[22].anim, (_texture *)resources[23].anim, 0, (_modelHeader *)resources[1].anim,
                            rec, -1, -1, 0);
    if (hasShield)
        modelDrawAttachment((_modelHeader *)resources[24].anim, (_texture *)resources[25].anim, 0, (_modelHeader *)resources[1].anim,
                            rec, -1, -1, 0);
}

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);

extern "C" int sprintf(char *dst, const char *fmt, ...);
void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);

// The trigger puts the knight on the boss meter and starts the boss music, one of four tracks.
void UndeadKnight::msg_trigger(int id)
{
    char name[32];
    strcpy(bossMeterName, "UndeadKnight");
    bossMeterCurrent = (int)hitPoints;
    soundResetStream(0);
    sprintf(name, "mx_boss_generic%d_l.vag", (eRand() & 3) + 1);
    soundStartMusic(name, 0x103);
}

// The meter follows its hit points.
void UndeadKnight::msg_hurt(float damage, GameObject *from, int kind)
{
    Creature::msg_hurt(damage, from, kind);
    strcpy(bossMeterName, "UndeadKnight");
    bossMeterCurrent = (int)hitPoints;
}

extern GameObject::resourceMap udkResourceMap[];
void objectAddToSlowRunList(GameObject *o);

// The knight starts without a horse, with a weapon and a shield, and rides in animation 10.
UndeadKnight::UndeadKnight(Point3 at, short h, char **tags) : Creature(at, h, udkResourceMap, 10.0f, tags)
{
    c28 = 0x14;
    turnSpeed = 1.2f;
    radius = 20.0f;
    createdFrame = frameNm;
    species = 0x10;
    flags64 |= 0x2020020000LL;
    hasWeapon = 1;
    hasShield = 1;
    resist[0] = -0.2f;
    resist[3] = 1.0f;
    resist[2] = 1.0f;
    resist[4] = 0.3f;
    speedScale = 1.3f;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    setParameters(24.0f, 1.4f, 1.95f, 4.2f, 10.5f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[10].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.2f, 1, 0.6f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.2f, 1, 0.6f, 2, 1.0f, 2, 0.0f, 0);
    setAnimEventFlags(5, 0.3f, 4, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.3f, 1, 0.8f, 1, 1.6f, 4, 0.0f, 0);
    setAnimEventFlags(0xE, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 2.0f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

#include "monsters.h"
#include "lightset.h"
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// Draft: the clone's states pick an animation of its model (idle 0, walk 1 and 3, stand 5, the one-shots 13 to 17 with a random
// delay in f100); states 8 and 9 keep the current state, 10 dies, the others go back to state 3.
void UndeadKnightClone::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20;
        break;
    case 15:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20;
        break;
    case 17:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20;
        break;
    case 16:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20;
        break;
    case 13:
        animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0.1f, 0x808);
        break;
    case 8:
    case 9:
        newState = state;
        break;
    case 10:
        flags |= 0x400D;
        f100 = frameNm + 3;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 6);
        death();
        break;
    default:
        setState(3);
        break;
    }
    state = newState;
}

void *blockAlloc(int n);

// Like the clone's, with the extra states: 19 summons a clone in front of its target (or of itself), 10 drops treasure
// and has the clone attack it, 8 and 9 keep their state while it rides or fights.
void UndeadKnight::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    flags64 &= ~0x200LL;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20;
        break;
    case 15:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20;
        break;
    case 17:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20;
        break;
    case 16:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20;
        break;
    case 13:
        animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0.1f, 0x808);
        break;
    case 18:
        flags64 |= 0x200LL;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        break;
    case 19: {
        Point3 at;
        short h;
        if (enemies.first) {
            GameObject *t = (GameObject *)enemies.first->object;
            Point3 base = t->pos;
            at = base;
            at += Point3(icos(heading - 0x7FFF) * 36.0f, isin(heading - 0x7FFF) * 36.0f, 0.0f);
            h = heading;
        } else {
            at = Point3(icos(heading) * 120.0f, isin(heading) * 120.0f, 0.0f);
            at += pos;
            h = heading;
        }
        UndeadKnightClone *c = new (blockAlloc(0xA90)) UndeadKnightClone(at, h, 0);
        if (c) {
            c->flags |= 2;
            listOnewayLink(&f3C4, LINKS(c), c);
        }
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 0.1f, 0x808);
        break;
    }
    case 20:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 0.1f, 0x808);
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9 || horse.first)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 0.1f, 0x10);
        break;
    case 9:
        if (horse.first)
            newState = state;
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.3f, 3);
        break;
    case 10:
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.8f, 0.6f, 2.0f, 0.25f, 0);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 6);
        if (f3C4.first)
            gameAttackResolver((GameObject *)f3C4.first->object, this, 5000.0f, 5000.0f, 0x2710, 0, 0, 0x40, 0, false);
        death();
        break;
    default:
        setState(3);
        break;
    }
    state = newState;
}

extern char levelName[];

UndeadKnightClone::UndeadKnightClone(Point3 at, short h, char **tags) : Creature(at, h, udkResourceMap, 10.0f, tags), light(at, 255, 128, 128, -16, 120.0f, 0.0f)
{
    c28 = 0x14;
    moveSpeed = 0;
    turnSpeed = 1.2f;
    damageTaken = 0;
    active = 0;
    state = 0;
    f9FC = 1;
    radius = 20.0f;
    createdFrame = frameNm;
    species = 0x10;
    fA88 = 1;
    flags64 |= 0x2202002LL << 16;
    resist[0] = -0.2f;
    resist[3] = 1.0f;
    resist[2] = 0.6f;
    resist[4] = 0.3f;
    speedScale = 1.3f;
    if (!strcmp(levelName + 0x51, "battle3"))
        setParameters(1.4f, 1.2f, 1.0f, 1.0f, 0.01f, 1);
    else
        setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.2f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[10].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.2f, 1, 0.6f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.2f, 1, 0.6f, 2, 1.0f, 2, 0.0f, 0);
    setAnimEventFlags(5, 0.3f, 4, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.3f, 1, 0.8f, 1, 1.6f, 4, 0.0f, 0);
    setAnimEventFlags(0xE, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}
