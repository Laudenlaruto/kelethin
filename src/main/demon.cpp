// Unit main/Demon.
#include "../ptrint.h"
#include "creature.h"
#include "gameobject.h"
#include "demon.h"
#include "soul.h"
#include "player.h"
#include "attribute.h"

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws the demon, and the attachment model of its attack variant (when it has one) on top.
void Demon::msg_draw()
{
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (attackVariant)
        modelDrawAttachment((_modelHeader *)resources[attackVariant].anim, (_texture *)resources[attackVariant + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
}

// Writes the word at 0xD0 (the attack variant) after the creature's own state.
int Demon::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = (int)(ptrint)fD0;
    buf += 4;
    return buf - start;
}

// Reads the saved attack variant and sets up the attacks that go with it.
int Demon::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    fD0 = (GameObject *)(ptrint)*(int *)(buf - 4);
    initAttackVariant();
    return buf - start;
}

// Everything is its enemy as for any creature, and the souls that are still free as well.
int Demon::isEnemy(GameObject *other)
{
    int r = Creature::isEnemy(other);
    if (!r && other && typeid(*other) == typeid(Soul) && !(other->flags & 8))
        r = 3;
    return r;
}

void objectAddToSlowRunList(GameObject *o);

// A demon: radius 20, 0.8 turn speed, half of them with a random attack variant 1..4, a creature of 1.4 / 1.2 / 1 / 1 / 1; its
// animation events (the sounds and effects of its attacks) are set for five of its animations.
Demon::Demon(Point3 pos, short h, char **tags) : Creature(pos, h, demonResourceMap, 10.0f, tags)
{
    turnSpeed = 0.8f;
    radius = 20.0f;
    resist[1] = -0.25f;
    createdFrame = frameNm;
    flags64 |= 0x8001LL << 18;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f100 = 0;
    f3C4 = 0;
    resist[0] = 1.0f;
    if ((int)eRand() * 0.0000152587890625f < 0.5f)
        fD0 = (GameObject *)(ptrint)((eRand() & 3) + 1);
    initAttackVariant();
    speedScale = 1.0f;
    attackVariant = 17;
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[8].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.3f, 1, 0.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.3f, 1, 0.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(14, 1.0f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(15, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);
void *blockAlloc(int size);

// The demon lets go of its weapon: the attachment model of its attack variant falls from where it was held, as a physical
// prop (and the demon is then drawn without it).
void Demon::dropWeapon()
{
    if (attackVariant) {
        Point3 held = pos;
        Point3 dir;
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading - 0x4001, &animation, 0, &held, &dir, 1.0f);
        PhProp *prop = (PhProp *)blockAlloc(sizeof(PhProp));
        if (prop)
            new (prop) PhProp(held, (char *)resources[0].id, (char *)resources[attackVariant].id,
                              (char *)resources[attackVariant + 1].id, 1, 0x4001, 0, 1.0f);
    }
    attackVariant = 0;
}

// Sets up the attacks that go with the attack variant in fD0: the demon's attack list is cleared, then variant 1 gets an
// attribute of type 0x15 scaled by the difficulty (with some random spread), 2 and 3 glow type 8, 4 glow type 6.
void Demon::initAttackVariant()
{
    clearAttributes(&attack);
    glowType = 0;
    switch ((ptrint)fD0) {
    case 1: {
            int base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(&attack, 0x15, base, (base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f))), 0);
            glowType = 2;
            break;
        }
    case 2:
    case 3:
        glowType = 8;
        break;
    case 4:
        glowType = 6;
        break;
    }
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// The demon's states: 0 idle, 1 wander, 3 walk (not from the attacks 6 and 8), 5 and 9 transitions, 6, 16, 17 and 13 one-shot
// attacks, 8 the same but waiting for the current one (states 6 and 9), 14 and 15 attack with a pause timer (f100), 10 dying
// (drops treasure, then calls death). Other states are taken as they are.
void Demon::setState(int newState)
{
    flags64 &= ~0x200LL;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 0x78 + 0x12C;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (state == 6 || state == 8)
            break;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        break;
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
        break;
    case 16:
        animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.1f, 0.1f, 8);
        break;
    case 17:
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 8);
        break;
    case 15:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
        f100 = stunStart + (int)((float)(int)eRand() * 0.0000152587890625f * 180.0f) + 0xF0;
        break;
    case 13:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0.1f, 8);
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 0x3C + 0x3C;
        flags64 |= 0x200;
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0.1f, 0x10);
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 3);
        break;
    case 10:
        f100 = stunStart;
        flags |= 0x4000;
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.8f, 0.6f, 2.0f, 0.25f, 0);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.3f, 6);
        death();
        break;
    }
    state = newState;
}
