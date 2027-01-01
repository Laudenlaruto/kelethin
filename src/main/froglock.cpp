// Unit main/Froglock.
#include "../ptrint.h"
#include "monsters.h"
#include "fx.h"
#include "player.h"
#include "gameobject.h"
#include "attribute.h"

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws it (the weapon effect of its attacks first while f3C0 is set), and the attachment of f3C0 on top.
void Froglock::msg_draw()
{
    if (f3C0)
        fxRunWeapon(&attack, (_modelHeader *)resources[f3C0].anim, &fxState, pos, heading,
                    (_modelHeader *)resources[1].anim, (AnimationState *)&animation, 0.5f, state == 6, 0, 1.0f, 0);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (f3C0)
        modelDrawAttachment((_modelHeader *)resources[f3C0].anim, (_texture *)resources[f3C0 + 2].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
}

// Writes the words at 0x3C0 and 0xD0 after the creature's own state.
int Froglock::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = f3C0;
    buf += 4;
    *(int *)buf = *(int *)&fD0;
    buf += 4;
    return buf - start;
}

// Reads them back and picks the attack variant again; a froglock that was in state 10 comes back with f3C0 cleared.
int Froglock::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    int v = *(int *)(buf - 4);
    buf += 4;
    f3C0 = v;
    *(int *)&fD0 = *(int *)(buf - 4);
    initAttackVariant();
    if (state == 10)
        f3C0 = 0;
    return buf - start;
}

// 1 while it is in the water: not yet out of it (f450 clear) with the dust off (quiet set), or f452 set with f451 clear.
int Froglock::bCrossingWater()
{
    if (f450 == 0 && quiet != 0)
        return 1;
    if (f452 != 0 && f451 == 0)
        return 1;
    return 0;
}

extern GameObject::resourceMap froglockResourceMap[];
int strticmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);

// A froglock: the trident or the blowgun by its name (f3C0 is the attachment resource), with a tenth of them getting a random attack
// variant (1..2 for the trident, 1..4 for the blowgun).
Froglock::Froglock(Point3 pos, short heading, char **tags, char *name) : Creature(pos, heading, froglockResourceMap, 10.0f, tags), attack()
{
    c28 = 0x23;
    turnSpeed = 1.2f;
    radius = 18.0f;
    createdFrame = frameNm;
    flags64 |= 0x8000LL << 18;
    resist[3] = 0.15f;
    species = 9;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f3C0 = 0x11;
    if (!strticmp(name, "froglocktrident")) {
        f3C0 = 0x11;
        if ((int)eRand() * 0.0000152587890625f < 0.1f)
            fD0 = (GameObject *)(ptrint)((eRand() & 1) + 1);
    } else if (!strticmp(name, "froglockblowgun")) {
        f3C0 = 0x10;
        if ((int)eRand() * 0.0000152587890625f < 0.1f)
            fD0 = (GameObject *)(ptrint)((eRand() & 3) + 1);
    }
    initAttackVariant();
    setParameters(1.1f, 1.0f, 1.0f, 1.0f, 1.0f, 1);
    chunkSet = 0;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[7].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(12, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(3, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(13, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 1.0f, 16, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 1.0f, 16, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

// Sets the glow type of its attack variant in fD0 (1..4); the trident (f3C0 0x11) variants 1 and 2 also get an attribute
// (0x17 / 0x16) scaled by the difficulty with some random spread.
void Froglock::initAttackVariant()
{
    clearAttributes(&attack);
    glowType = 0;
    if (f3C0 == 0x11) {
    int base;
        switch ((ptrint)fD0) {
        case 1: {
            base = skills[26]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(&attack, 0x17, base, (int)((float)base + range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            glowType = 4;
            break;
        }
        case 2: {
            base = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(&attack, 0x16, base, (int)((float)base + range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            glowType = 3;
            break;
        }
        }
    } else {
        switch ((ptrint)fD0) {
        case 1:
            glowType = 4;
            break;
        case 2:
            glowType = 3;
            break;
        case 3:
        case 4:
            glowType = 2;
            break;
        }
    }
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);
void *blockAlloc(int size);

// The froglock's states, as for the other creatures: 0 idle, 1 wander, 3 walk (the animation depends on f3C0 and on whether an
// enemy is in the zone), 5 and 9 transitions, 6, 13 and 14 attacks, 7 and 15 other moves, 8 hurt (waits for the current move),
// 10 dying (drops treasure and its weapon). Other states are taken as they are.
void Froglock::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        if (quiet)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.3f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        if (quiet && f451)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 7:
        if (quiet && f451)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        f100 = stunStart + 0xB4;
        break;
    case 3:
        resetRouting();
        if (f3C0 == 0x10) {
            if (quiet && f451) {
                if (enemyInZone(400.0f, 0x1770))
                    animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0x803);
                else
                    animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0x803);
            } else {
                if (enemyInZone(400.0f, 0x1770))
                    animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 0x803);
                else
                    animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0x803);
            }
        } else {
            if (quiet && f451)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0x803);
            else
                animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0x803);
        }
        animGlobalSync(&animation);
        break;
    case 5:
        if (f3C0 == 0x10)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 3);
        break;
    case 15:
        if (quiet && f451)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 0x803);
        animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0.1f, 0x810);
        break;
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 0.1f, 8);
        break;
    case 13:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
        f100 = eRand() % 0xF;
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0.1f, 8);
        f100 = eRand() % 0xF;
        break;
    case 9:
        if (quiet)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.3f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9 || state == 15)
            newState = state;
        else if (state == 6 && (animation.status & 8))
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0.1f, 0x10);
        break;
    case 10:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[4 + (eRand() & 1)].anim, 0.3f, 6);
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.8f, 0.6f, 2.0f, 0.25f, 0);
        if (!(flags & 2) && f3C0) {
            Point3 held = pos;
            Point3 dir;
            modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading - 0x4000, &animation, 0, &held, &dir, 1.0f);
            PhProp *prop = (PhProp *)blockAlloc(sizeof(PhProp));
            if (prop)
                new (prop) PhProp(held, (char *)resources[0].id, (char *)resources[f3C0].id, (char *)resources[f3C0 + 2].id, 1,
                                  0x4001, 0, speedScale);
            f3C0 = 0;
        }
        death();
        break;
    }
    state = newState;
}
