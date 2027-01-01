// Unit main/VampireLord.
#include "creature.h"
#include "animationstate.h"
#include "resource.h"

void makeExplosion(Point3 at, float size);

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);

// The meter follows its hit points; below half of them it goes into state 0x15, once.
void VampireLord::msg_hurt(float damage, GameObject *from, int kind)
{
    Creature::msg_hurt(damage, from, kind);
    strcpy(bossMeterName, "VampireLord");
    bossMeterCurrent = (int)hitPoints;
    if (hitPoints < maxHitPoints * 0.5f && enraged == 0) {
        setState(0x15);
        enraged = 1;
    }
}

void animGlobalSync(AnimationState *a);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);

// The lord's states pick an animation of its model; the wings flag (0x3C0) selects the flying variants, states 14 to 17
// are the attacks that count down the combo counter at 0x3D4, 10 dies. It goes back to a lord (convertToLord) after every state
// but 7 and 10 while it is a bat.
void VampireLord::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    flags64 &= ~0x200LL;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x5A + 0x5A;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.1f, 0x803);
        break;
    case 21:
        soundPlaySequence((AnimationHeader *)resources[24].anim, this, 1.0f);
        f3C8 = 0;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.4f, 6);
        f100 = (int)((double)stunStart + 90.0);
        break;
    case 7:
        soundPlaySequence((AnimationHeader *)resources[24].anim, this, 1.0f);
        f3C8 = 0;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 6);
        f100 = stunStart + 0xF0;
        break;
    case 3:
        if (state != 3) {
            if (f3C0)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 0x803);
            else
                animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.1f, 0x803);
            animGlobalSync(&animation);
        }
        break;
    case 5:
        if (f3C0)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 3);
        break;
    case 18:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[4].anim, 0.1f, 6);
        f100 = stunStart + eRand() % 0x78 + 0xB4;
        break;
    case 19:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.5f, 4);
        animAddOneShot(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 0.1f, 0x20);
        f3CC = 0;
        f100 = stunStart + eRand() % 0x78 + 0x12C;
        break;
    case 6:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 3);
        f100 = 0x14;
        break;
    case 20:
        flags64 |= 0x200LL;
        if (f3C0) {
            if (f3D4 >= 3)
                soundPlaySequence((AnimationHeader *)resources[23].anim, this, 1.0f);
            animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.3f, 3);
        } else {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.3f, 3);
        }
        break;
    case 13: {
        float t = 0.1f;
        f3E0 = 0;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[8].anim, t, t, 0x808);
        f3CC = 0;
        break;
    }
    case 14:
        if (f3D4 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0x803);
            animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.2f, 0.2f, 0x808);
        } else {
            if (f3D4 == 1)
                f3DC = stunStart + eRand() % 3 * 60 + 0xF0;
            animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.2f, 0.2f, 0x808);
        }
        if (f3D4)
            f3D4--;
        break;
    case 15:
        if (f3D4 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0x803);
            animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.2f, 0.2f, 0x808);
        } else {
            if (f3D4 == 1)
                f3DC = stunStart + eRand() % 3 * 60 + 0xF0;
            animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.2f, 0.2f, 0x808);
        }
        if (f3D4)
            f3D4--;
        break;
    case 16:
        if (f3D4 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0x803);
            animAddOneShot(&animation, (AnimationHeader *)resources[15].anim, 0.2f, 0.2f, 0x808);
        } else {
            if (f3D4 == 1)
                f3DC = stunStart + eRand() % 3 * 60 + 0xF0;
            animAddOneShot(&animation, (AnimationHeader *)resources[15].anim, 0.2f, 0.2f, 0x808);
        }
        if (f3D4)
            f3D4--;
        break;
    case 17:
        f3E0 = 0;
        if (f3D4 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0x803);
            animAddOneShot(&animation, (AnimationHeader *)resources[12].anim, 0.2f, 0.2f, 0x808);
        } else {
            if (f3D4 == 1)
                f3DC = stunStart + (eRand() & 3) * 60 + 0xF0;
            animAddOneShot(&animation, (AnimationHeader *)resources[12].anim, 0.2f, 0.2f, 0x808);
        }
        if (f3D4)
            f3D4--;
        break;
    case 9:
        newState = 8;
    case 8:
        if (state == 6 && (animation.status & 8)) {
            newState = state;
            break;
        }
        if (f3C0 && (flags64 & 0x200)) {
            animAddOneShot(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0.1f, 0x810);
            break;
        }
        newState = state;
        break;
    case 10:
        soundPlaySequence((AnimationHeader *)resources[24].anim, this, 1.0f);
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.4f, 0.25f, "vampirefang");
        f3C8 = 0;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 6);
        f100 = stunStart + eRand() % 0xB4 + 0xB4;
        death();
        break;
    case 22:
        break;
    }
    if (hasCustomModel) {
        if (newState != 7 && newState != 10)
            convertToLord();
    }
    state = newState;
}

// Turns back into a lord: an explosion with its sound, its own model is used again with the animation of resource 3, and the flags 0x1 and 0x100000 are
// cleared.
void VampireLord::convertToLord()
{
    makeExplosion(pos, 4.0f);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_explarrow_hit.anm"), this, 1.0f);
    hasCustomModel = 0;
    ((AnimationState *)&animation)->count = 0;
    animAdd((AnimationState *)&animation, (AnimationHeader *)resources[3].anim, 1);
    flags &= ~1;
    flags64 &= ~0x100000LL;
}

// Turns into a bat: its own model is no longer used, the bat's flying animation starts, and the flags 0x1 and 0x100000 are set.
void VampireLord::convertToBat()
{
    hasCustomModel = 1;
    ((AnimationState *)&animation)->count = 0;
    animAdd((AnimationState *)&animation, (AnimationHeader *)lumpFindResource("bat.lmp", "bat_move.anm"), 0x801);
    flags |= 1;
    flags64 |= 0x100000;
}

void modelSetShadowBrightness(float f);
void modelResetOptionalParams();
void modelSetRelightAttachment(Point3 at);
void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws the bat model while it is a bat; otherwise the lord, and the wings (resources 21 and 22) once flag 0x3C0 is set.
void VampireLord::msg_draw()
{
    if (hasCustomModel) {
        modelSetShadowBrightness(0.0f);
        _modelHeader *m = (_modelHeader *)lumpFindResource("bat.lmp", "bat.vif");
        _texture *t = (_texture *)lumpFindResource("bat.lmp", "bat.tex");
        draw(m, t, 0);
        modelResetOptionalParams();
    } else {
        modelSetShadowBrightness(0.0f);
        _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
        modelResetOptionalParams();
        if (f3C0) {
            modelSetRelightAttachment(pos);
            lightSetAmbientOffset(attack.pad18);
            modelDrawAttachment((_modelHeader *)resources[21].anim, (_texture *)resources[22].anim, 0, (_modelHeader *)resources[1].anim,
                                rec, -1, -1, 0);
            lightResetOptionalParams();
            modelResetOptionalParams();
        }
    }
}

#include "monsters.h"
#include "list.h"

extern GameObject::resourceMap vampireResourceMap[];
void animRandomizeTime(AnimationState *a);
void objectAddToSlowRunList(GameObject *o);

// A plain vampire: a small (radius 18) creature with a random one of eight chunk sets.
Vampire::Vampire(Point3 at, short h, char **tags) : Creature(at, h, vampireResourceMap, 10.0f, tags)
{
    turnSpeed = 0.7f;
    radius = 18.0f;
    createdFrame = frameNm;
    resist[0] = -0.2f;
    resist[3] = 1.0f;
    resist[4] = 0.3f;
    resist[2] = 1.0f;
    moveSpeed = 0;
    active = 0;
    species = 0x10;
    flags64 |= 0x400000000LL;
    state = 0;
    setParameters(0.8f, 1.0f, 0.8f, 1.0f, 1.0f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[15].anim, 1);
    animRandomizeTime(&animation);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    chunkSet |= 1 << (eRand() & 7);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    finishConstruction();
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// The vampire's states pick an animation of its model; 8 and 9 are the one-shot attacks (they keep the state while
// the animation flag 8 is set), 10 dies and drops treasure, the unlisted states leave the state alone.
void Vampire::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    AnimationHeader *h;
    float t;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x5A + 0x5A;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 13:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        if (state != 3)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
        break;
    case 15: {
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
        short d = findClearPath(pos, heading, eRand() & 1, 3.0f) - heading;
        int idx;
        if (d < -0x2000 && d > -0x6000)
            idx = 11;
        else if (d >= 0x2000 && d < 0x6000)
            idx = 10;
        else
            idx = 12;
        animAddOneShot(&animation, (AnimationHeader *)resources[idx].anim, 0.01f, 0.1f, 0x808);
        break;
    }
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 0xF0 + 0xF0;
        break;
    case 6:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 0x808);
        f100 = 0x14;
        break;
    case 16:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[3 + (eRand() & 1)].anim, 0.1f, 0.1f, 0x808);
        f100 = 0x14;
        break;
    case 9:
        newState = 8;
    case 8:
        if (state == 6 && (animation.status & 8))
            newState = state;
        if (state == 0x10 && (animation.status & 8)) {
            newState = state;
            break;
        }
        animAddOneShot(&animation, (AnimationHeader *)resources[13 + (eRand() & 1)].anim, 0.1f, 0.1f, 0x810);
        break;
    case 10:
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.4f, 0.25f, "vampirefang");
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7 + eRand() % 3].anim, 0.3f, 0x806);
        f100 = stunStart;
        flags |= 0x4000;
        death();
        break;
    }
    state = newState;
}

void fxRunCreatureFire(_modelHeader *m, AnimationState *a, Point3 at, short h, FxCreatureState *fx, float f0, float f1, float f2,
                       float f3);

// Draft: the plain vampire's brain. Idle and wander states look for an enemy, 3 chases it and picks one of the attacks (6, 15 and
// 16), 10 is the burning death that removes it from the run list.
void Vampire::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.5f);
    updateEnemy();
    move2(Point3(0.0f, 0.0f, 0.0f));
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
    case 13:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x4650))
            setState(3);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone(radius + 20.0f, 0x1388)) {
            setState(6);
        } else if (enemyInZone(90.0f, 0xBB8)) {
            if ((eRand() & 3) == 0)
                setState(15);
            else
                setState(16);
        } else if (objectIsCrowded((GameObject *)enemies.first->object, radius * 6.0f, radius * 3.0f, 0)) {
            setState(14);
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 0x1388))
            setState(6);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 15:
        if (!(animation.status & 8))
            setState(3);
        break;
    case 14:
        if (enemies.first) {
            if (f100 < stunStart) {
                setState(3);
            } else if (!objectIsCrowded((GameObject *)enemies.first->object, radius * 6.0f, radius * 3.0f, 1)) {
                setState(3);
            }
            turnToFaceEnemy();
        } else {
            setState(0);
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
            setState(15);
        break;
    case 16:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(80.0f, statA, statB, statC, 8, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 10:
        fxRunCreatureFire((_modelHeader *)resources[1].anim, &animation, pos, heading, &fx, 1.0f, speedScale, bodyOffset,
                          (float)(unsigned char)c28);
        if (f100 + 0x3C < stunStart) {
            flags |= 2;
            flags64 |= 0x20000000000LL;
        }
        if ((float)f100 + 75.0f < (float)stunStart)
            objectRemoveFromRunList(this);
        break;
    }
}

extern GameObject::resourceMap vampirelordResourceMap[];

// A vampire lord: radius 18, starts as the lord model (no bat yet); the "wings" tag turns the wings model on.
VampireLord::VampireLord(Point3 at, short h, char **tags) : Creature(at, h, vampirelordResourceMap, 10.0f, tags)
{
    turnSpeed = 1.3f;
    radius = 18.0f;
    createdFrame = frameNm;
    flags64 |= 0x20420000000LL;
    resist[0] = -0.2f;
    species = 0x10;
    moveSpeed = 0;
    active = 0;
    state = 0;
    resist[3] = 1.0f;
    resist[2] = 1.0f;
    resist[4] = 0.3f;
    hasCustomModel = 0;
    f3D4 = 0;
    f3D8 = 0;
    f3E0 = 0;
    f3C8 = 0;
    enraged = 0;
    f3F4 = 0;
    f3FC = 0;
    f3F8 = 0;
    f400 = 0;
    f3DC = f3D0 = stunStart + 0x12C;
    setParameters(24.0f, 1.4f, 1.95f, 4.2f, 10.5f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[5].anim, 1);
    animRandomizeTime(&animation);
    objectAddToSlowRunList(this);
    lumpLoad("bat.lmp");
    setAnimEventFlags(0x12, 0.3f, 1, 1.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xD, 0.3f, 1, 0.499999f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xE, 0.2f, 1, 0.600001f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xF, 0.7f, 1, 1.199984f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xC, 0.9f, 1, 1.2f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(9, 0.5f, 1, 2.0f, 2, 0.3f, 4, 0.4f, 8);
    setAnimEventFlags(8, 1.2f, 1, 1.8f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.7f, 1, 1.0f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x14, 2.0f, 0x40, 2.1f, 0x80, 0.0f, 0, 0.0f, 0);
    chunkSet = 0;
    f3C0 = 0;
    if (!findTagInt("wings", 0))
        chunkSet |= 2;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    finishConstruction();
}
