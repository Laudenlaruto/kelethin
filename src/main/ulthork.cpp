// Unit main/Ulthork.
#include "ulthork.h"
#include "fx.h"
#include "gameobject.h"
#include "skill.h"
#include "skillobjects.h"
#include "item.h"
#include "vec.h"

void modelSetShadowScale(float scale);
void modelResetOptionalParams(void);
void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

extern GameObject::resourceMap ulthorkResourceMap[];
void objectAddToSlowRunList(GameObject *o);

// Picks one of its three phases at random: 2 glows (and carries its weapon from the start).
Ulthork::Ulthork(Point3 pos, short heading, char **tags) : Creature(pos, heading, ulthorkResourceMap, 10.0f, tags)
{
    c28 = 0x5A;
    turnSpeed = 1.2f;
    radius = 35.0f;
    flags64 |= 0x8001LL << 18;
    resist[1] = 1.0f;
    resist[0] = -0.3f;
    createdFrame = frameNm;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f100 = 0;
    speedScale = (float)(int)eRand() * (1.0f / 65536.0f) * 0.3f + 0.8f;
    phase = eRand() % 3;
    chunkSet = 0;
    if (phase == 2) {
        glowType = 6;
        f3C0 = 0x17;
        chunkSet = 1;
    } else {
        f3C0 = 0x13 + (eRand() & 1) * 2;
    }
    setParameters(8.0f, 1.2f, 2.0f, 1.0f, 1.0f, 1);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[14].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(5, 0.2f, 1, 0.4f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.2f, 1, 0.4f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(7, 0.2f, 1, 0.4f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x12, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

void animGlobalSync(AnimationState *a);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void objectAddToRunList(GameObject *o);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);

// Starts the animation (and the timers) of the new state; state 14 is the wake-up that falls into state 0.
void Ulthork::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 14:
        flags &= ~9;
        flags64 |= 0x8000LL << 17;
        setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
        if (phase == 2)
            f3C0 = 0x17;
        else
            f3C0 = 0x13 + (eRand() & 1) * 2;
        objectAddToRunList(this);
        newState = 0;
        glow.r = 0;
        glow.g = 0x80;
        glow.b = 0xFF;
        glow.a = 0x32;
        glow.r2 = 0;
        glow.g2 = 0x80;
        glow.b2 = 0xFF;
        glow.pad = 0x96;
        // fall through
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 0x78 + 0x12C;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (state != 3 && state != 6) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 0x803);
            animGlobalSync(&animation);
        }
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        break;
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[5 + eRand() % 3].anim, 0.1f, 0.1f, 8);
        break;
    case 13: {
        float t = 0.1f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[18].anim, t, t, 8);
        float base = (float)(stunStart + 0xB4);
        f100 = (int)(base + (float)(int)eRand() * (1.0f / 65536.0f) * 180.0f);
        break;
    }
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[10 + (eRand() & 3)].anim, 0.1f, 0.1f, 0x10);
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.3f, 3);
        break;
    case 10:
        if (!(flags64 & (0x8000LL << 17)))
            dropTreasure(pos, heading, 36.0f, 2.0f, 1.8f, 0.6f, 2.0f, 0.25f, 0);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8 + (eRand() & 1)].anim, 0.3f, 6);
        if (!(flags & 2) && f3C0) {
            Point3 attach = pos;
            Point3 dir;
            modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading - 0x4000, &animation, 0, &attach, &dir, 1.0f);
            new (blockAlloc(sizeof(PhProp))) PhProp(attach, (char *)resources[0].id, (char *)resources[f3C0].id,
                                                    (char *)resources[f3C0 + 1].id, 1, 0x4101, 0, speedScale);
            f3C0 = 0;
        }
        death();
        break;
    }
    state = newState;
}

extern Skill *skills[];

// States: 0 and 1 wait and wander, 3 closes in, 5 and 6 are the melee wait and swing, 13 casts (a frost shock, a frost
// storm, or healing a fallen ally).
void Ulthork::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int events = creatureAdvanceAnimation(1.0f);
    slideBack(0.3f);
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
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
        if (!enemies.first)
            setState(0);
        else if (enemyInZone(radius + 20.0f, 5000))
            setState(6);
        else if (enemyInZone(radius + 20.0f, 0x7FFF))
            turnToFaceEnemy();
        else if (phase == 2 && enemyInZone2(0.0f, 400.0f, heading, 5000, 0.0f, 1))
            setState(13);
        else
            steerAndRouteToEnemy();
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 5000))
            setState(6);
        else if (phase == 2 && enemyInZone(400.0f, 5000))
            setState(13);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (events & 1) {
                if (!(eRand() & 7))
                    produceMeleeDamage(36.0f, statA, statB, statC, 0x80008, 0);
                else if (!(eRand() & 3))
                    produceMeleeDamage(36.0f, statA, statB, statC, 0x40008, 0);
                else
                    produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
            }
            if (events & 2) {
                if (eRand() % 5 == 0)
                    setState(3);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 13:
        if (enemies.first) {
            Point3 aim = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
            findEnemyLeadPosition(400.0f, &aim);
            if (events & 1) {
                int spell = eRand() & 1;
                GameObject *fallen = ISeeDeadPeople(300.0f);
                if (fallen)
                    spell = 2;
                switch (spell) {
                case 0: {
                    setCastGlow();
                    short yaw = creatureFindLeadYaw(firstEnemy(), 350.0f);
                    new (blockAlloc(sizeof(ShockOfFrost))) ShockOfFrost(pos + Point3(0.0f, 0.0f, height * 0.5f), yaw,
                                                                        (int)worldDifficulty, this, skills[23]);
                    break;
                }
                case 1: {
                    setCastGlow();
                    int count = skills[58]->evaluateRampAtRank(0, (int)worldDifficulty, this);
                    int range = skills[58]->evaluateRampAtRank(1, (int)worldDifficulty, this) * 12;
                    int time = skills[58]->evaluateRampAtRank(2, (int)worldDifficulty, this) * 60;
                    float speed = skills[58]->evaluateRampAtRank(3, (int)worldDifficulty, this);
                    Point3 way;
                    way.x = icos(heading) * speed;
                    way.y = isin(heading) * speed;
                    way.z = 0.0f;
                    new (blockAlloc(sizeof(FrostStormSpell))) FrostStormSpell(aim, time, range, count, this, way);
                    break;
                }
                case 2:
                    if (fallen) {
                        setCastGlow();
                        ((Creature *)fallen)->setState(14);
                        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_heal.anm"), fallen, 1.0f);
                    }
                    break;
                }
            }
            turnToFaceEnemy();
        }
        if (f100 < stunStart)
            setState(3);
        else if (enemyInZone(radius + 20.0f, 5000))
            setState(6);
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
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}

// Draws it (the weapon effect of its attacks first while f3C0 is set), its shadow twice as big; the second model of the
// resource map goes on it in the form the phase picks, and the attachment of f3C0 on top.
void Ulthork::msg_draw()
{
    if (f3C0)
        fxRunWeapon(&attack, (_modelHeader *)resources[f3C0].anim, &fxState, pos, heading,
                    (_modelHeader *)resources[1].anim, (AnimationState *)&animation, 0.5f, state == 6, 0, 1.0f, 0);
    modelSetShadowScale(2.0f);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[phase + 2].anim, 0);
    modelResetOptionalParams();
    if (f3C0)
        modelDrawAttachment((_modelHeader *)resources[f3C0].anim, (_texture *)resources[f3C0 + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
}

int Ulthork::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = f3C0;
    buf += 4;
    *(int *)buf = phase;
    buf += 4;
    return buf - start;
}

int Ulthork::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    f3C0 = *(int *)(buf - 4);
    buf += 4;
    int v = *(int *)(buf - 4);
    glowType = 0;
    chunkSet = 0;
    phase = v;
    if (phase == 2) {
        glowType = 6;
        chunkSet = 1;
    }
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    if (state == 10)
        f3C0 = 0;
    return buf - start;
}
