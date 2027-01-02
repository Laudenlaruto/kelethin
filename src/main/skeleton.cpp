// Unit main/Skeleton.
#include "../ptrint.h"
#include "monsters.h"
#include "balance.h"
extern GameObject::resourceMap skeletonResMap[];    // the weapon, shield and helmet models of the skeletons (up here: Skeleton::setState's
                                                    // code depends on how much text comes before this name)
#include "fx.h"
#include "attribute.h"

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Saves what the skeleton keeps beyond the creature: f3C8, f3D0, f460 and fD0.
int Skeleton::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = f3C8;
    buf += 4;
    *(int *)buf = f3D0;
    buf += 4;
    *(int *)buf = f460;
    buf += 4;
    *(int *)buf = *(int *)&fD0;
    buf += 4;
    return buf - start;
}

// Reads them back and sets its type again; a skeleton in state 10 comes back with f464 cleared.
int Skeleton::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    f3C8 = *(int *)(buf - 4);
    buf += 4;
    f3D0 = *(int *)(buf - 4);
    buf += 4;
    f460 = *(int *)(buf - 4);
    buf += 4;
    *(int *)&fD0 = *(int *)(buf - 4);
    initType(1);
    if (state == 10)
        f464 = 0;
    return buf - start;
}


// A shield-bearing skeleton walking or running (state 3 or 5) turns to fight (state 15) when an alert of kind 2 comes from
// within about 55 degrees of the way it faces.
void Skeleton::msg_alert(int kind, float radius, Point3 where, GameObject *who)
{
    if (kind == 2 && f460 != 0) {
        if (state == 3 || state == 5) {
            if (who) {
                int r = iatan2(who->pos.y - pos.y, who->pos.x - pos.x);
                if ((unsigned)(r - heading + 0x270F) < 0x4E1F)
                    setState(15);
            }
        }
    }
}

// Whatever a creature fights is its enemy (one more than that says); besides, a skeleton that is not charmed fights the
// other skeletons of the opposite side (f3CC 1 and 2).
int Skeleton::isEnemy(GameObject *other)
{
    int result = 0;
    int r = Creature::isEnemy(other);
    if (r)
        result = r + 1;
    if (other) {
        if (result == 0) {
            if (typeid(*other) == typeid(Skeleton)) {
                if (!(other->flags & 8)) {
                    if (charmTimer == 0) {
                        if (f3CC == 2 && ((Skeleton *)other)->f3CC == 1) {
                            result = 1;
                        } else {
                            int c = (signed char)(unsigned char)f3CC;
                            if (c == 1) {
                                if (((Skeleton *)other)->f3CC == 2)
                                    result = c;
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

// Draws it (the weapon effect of its attacks first while it carries its sword), then the sword on top.
void Skelight::msg_draw()
{
    if (f3C0)
        fxRunWeapon(&attack, (_modelHeader *)lumpFindResource("equipmnt.lmp", "long_sword1.vif"), &fxState, pos,
                    heading, (_modelHeader *)resources[1].anim, (AnimationState *)&animation, 0.5f, state == 6, 0, 1.0f, 0);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (f3C0) {
        _modelHeader *sword = (_modelHeader *)lumpFindResource("equipmnt.lmp", "long_sword1.vif");
        modelDrawAttachment(sword, (_texture *)lumpFindResource("equipmnt.lmp", "long_sword1.tex"), 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    }
}

// Saves its state, difficulty, sword flag, f0D0 and whether either of two flag bits is set.
int Skelight::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = f55;
    buf += 4;
    *(int *)buf = f450;
    buf += 4;
    *(int *)buf = f3C0;
    buf += 4;
    *(int *)buf = *(int *)&fD0;
    buf += 4;
    *buf = (flags64 & 0xC00000) != 0;
    buf += 1;
    return buf - start;
}

// Reads them back, arms it again and sets its parameters at the saved difficulty.
int Skelight::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    int t = *(int *)(buf - 4);
    f55 = t;
    buf += 4;
    f450 = *(int *)(buf - 4);
    buf += 4;
    f3C0 = *(int *)(buf - 4);
    buf += 4;
    *(int *)&fD0 = *(int *)(buf - 4);
    buf += 1;
    if (*(buf - 1))
        flags64 |= 0x400000;
    initWeapon();
    float saved = worldDifficulty;
    worldDifficulty = (float)f450;
    setParameters(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0);
    worldDifficulty = saved;
#ifdef FAYDARK_PC
    if (host_balance && f450 > 32)              // a stronger one does not pay more when it dies: 32 is the original's strongest
        statD = powf(32.0f, 1.322f) * 8.0f;
#endif
    return buf - start;
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

extern GameObject::resourceMap skelightResourceMap[];
void objectAddToRunList(GameObject *o);
#include "player.h"

Skelight::Skelight(Point3 at, short h, char **tags, char flag, int difficulty) :
    Creature(at, h, skelightResourceMap, 10.0f, tags)
{
    c28 = 0x14;
    turnSpeed = 1.2f;
    radius = 15.0f;
    createdFrame = frameNm;
    flags64 |= 0x10000LL;
    f3C0 = 4;
    moveSpeed = 0;
    damageTaken = 0;
    active = 0;
    state = 0;
    resist[3] = 1.0f;
    resist[2] = 1.0f;
    if (flag)
        fD0 = (GameObject *)(ptrint)(eRand() % 3 + 1);
    initWeapon();
    f450 = difficulty;
    float saved = worldDifficulty;
    worldDifficulty = (float)difficulty;
    setParameters(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1);
    worldDifficulty = saved;
#ifdef FAYDARK_PC
    if (host_balance && f450 > 32)              // a stronger one does not pay more when it dies: 32 is the original's strongest
        statD = powf(32.0f, 1.322f) * 8.0f;
#endif
    chunkSet = 0;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[7].anim, 0xC);
    setState(13);
    objectAddToRunList(this);
    charmTimer = -1;
    setAnimEventFlags(3, 0.2f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.2f, 1, 1.0f, 1, 0.0f, 0, 0.0f, 0);
    finishConstruction();
    active = 1;
}

// Gives its attacks the glow and the attribute of its variant (fD0), scaled by the difficulty with some random spread.
void Skelight::initWeapon()
{
    glowType = 0;
    clearAttributes(&attack);
    switch ((ptrint)fD0) {
    case 1:
        {
            int base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(&attack, 0x15, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
        }
        glowType = 2;
        break;
    case 2:
        {
            int base = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(&attack, 0x16, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
        }
        glowType = 3;
        break;
    case 3:
        {
            int base = skills[12]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(&attack, 0x18, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
        }
        glowType = 1;
        break;
    }
}

// Sets up its kind (fD0, 0 to 4) with the arms that it has (f3C8): its size, which attributes its blows have and what glows about it.
void Skeleton::initType(bool flag)
{
    setParameters(1.3f, 1.2f, 1.0f, 1.0f, 1.0f, !flag);
    flags64 &= ~(0x128LL << 32);
    glowType = 0;
    if (chunkSet & 0x21E00)
        flags64 |= 0x8000LL << 20;
    else if (chunkSet & 0x1DE000)
        flags64 |= 0x8000LL << 22;
    else
        flags64 |= 0x8000LL << 25;
    if (f3CC)
        homeRadius = 200.0f;
    else
        homeRadius = 1000.0f;
    item::description *d = &attack;
    clearAttributes(d);
    switch ((ptrint)fD0) {
    case 1:
        if (f3C8 == 4) {
            glowType = 3;
        } else if (f3C8 == 2 || f3C8 == 3) {
            {
                int base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x15, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 2;
        } else {
            {
                int base = skills[12]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x18, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 1;
        }
        break;
    case 2:
        if (f3C8 == 4) {
            glowType = 2;
        } else {
            {
                int base = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x16, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 3;
        }
        break;
    case 3:
        if (f3C8 == 4)
            glowType = 2;
        break;
    case 4:
        if (f3C8 == 4)
            glowType = 8;
        break;
    }
}

// Item 1-5 and 8 break chunks of the model off (the masks per item in a static list, each chunk still
// in activeChunks becomes a physical prop); 6 and 7 drop its weapon (f3D0) and shield (f460).
void Skeleton::dropItem(int which)
{
    static long long partlist[17];
    partlist[0] = 0;
    switch (which) {
    case 1:
        partlist[0] = 0xFE00LL << 40;
        partlist[1] = 0xC0;
        partlist[2] = 0;
        break;
    case 2:
        partlist[0] = 0x80000;
        partlist[1] = 0x100000;
        partlist[2] = 0x200000;
        partlist[3] = 0x10000010LL << 32;
        partlist[4] = 0;
        break;
    case 3:
        partlist[0] = 0x10000;
        partlist[1] = 0x20000;
        partlist[2] = 0x40000;
        partlist[3] = 0x20000020LL << 32;
        partlist[4] = 0;
        break;
    case 4:
        partlist[0] = 2;
        partlist[1] = 0x4000;
        partlist[2] = 0x8000;
        partlist[3] = 0;
        break;
    case 5:
        partlist[0] = 1;
        partlist[1] = 0x1000;
        partlist[2] = 0x2000;
        partlist[3] = 0;
        break;
    case 8:
        partlist[0] = 0xC0;
        partlist[1] = 0x338;
        partlist[2] = 0xC04;
        partlist[3] = 0x10000;
        partlist[4] = 0x20000;
        partlist[5] = 0x80000;
        partlist[6] = 0x100000;
        partlist[7] = 1;
        partlist[8] = 2;
        partlist[9] = 0x1000;
        partlist[10] = 0x4000;
        partlist[11] = 0x40000;
        partlist[12] = 0x200000;
        partlist[13] = 0x8000;
        partlist[14] = 0x2000;
        partlist[15] = 0xFE00LL << 40;
        partlist[16] = 0;
        break;
    }
    long long active = activeChunks;
    for (int i = 0; partlist[i]; i++) {
        long long m = partlist[i];
        long long part = active & m;
        if (part) {
            new (blockAlloc(sizeof(PhProp))) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                                  (char *)resources[1].id, (char *)resources[2].id, part, 0x107, 0, 1.0f);
            active &= ~m;
        }
    }
    activeChunks = active;
    if ((f3D0 && (which == 6 || !(active & 0x40000))) || (f3D0 >= 0x53 && f3D0 < 0x62 && !(active & 0x200000))) {
        Point3 at(pos.x, pos.y, pos.z + 36.0f);
        new (blockAlloc(sizeof(PhProp))) PhProp(at, (char *)skeletonResMap[0].id, (char *)skeletonResMap[f3D0].id, (char *)skeletonResMap[f3D0 + 1].id, 1,
                                               0x4103, 0, 1.0f);
        f3D0 = 0;
    }
    if (f460 && (which == 7 || !(activeChunks & 0x200000))) {
        Point3 at(pos.x, pos.y, pos.z + 36.0f);
        new (blockAlloc(sizeof(PhProp))) PhProp(at, (char *)skeletonResMap[0].id, (char *)skeletonResMap[f460].id, (char *)skeletonResMap[f460 + 1].id, 1,
                                               0x4103, 0, 1.0f);
        f460 = 0;
    }
}

void Skelight::msg_run()
{
    if (state != 13)
        newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.7f);
    updateEnemy();
    switch (state) {
    case 13:
        if (animation.status & 0x80)
            setState(0);
        addEffect(7, pos);
        break;
    case 0:
        if (enemies.first)
            setState(3);
        else if (bFarFromHome())
            setState(1);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (f100 < stunStart)
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first)
            setState(0);
        else if (enemyInZone(radius + 50.0f, 0x1770))
            setState(6);
        else if (enemyInZone(radius + 30.0f, 0x7FFF))
            turnToFaceEnemy();
        else
            steerAndRouteToEnemy();
        break;
    case 5:
        if (enemyInZone(radius + 50.0f, 0x1770))
            setState(6);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, &attack);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 8:
        setState(3);
        break;
    }
}

void Skelight::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        f100 = stunStart + 0x3C;
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        f100 = stunStart + 0x12C;
        break;
    case 3:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        break;
    case 6:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[3 + (eRand() & 1)].anim, 0.1f, 0.1f, 0x808);
        f100 = 1;
        break;
    case 8:
        newState = state;
        break;
    case 10:
        flags |= 2;
        flags64 |= 0x20000000000LL;
        dropItem(8);
        objectAddToDeleteList(this);
        break;
    case 13:
        break;
    }
    state = newState;
}

// Hurt by anything but another skeleton.
void Skeleton::msg_hurt(float damage, GameObject *from, int kind)
{
#ifdef FAYDARK_PC
    if (!from && host_balance)                  // some spells (Shock of Frost, Shock) do not say who cast them: in the original they do nothing to a skeleton
        return Creature::msg_hurt(damage, from, kind);
#endif
    if (from && typeid(*from) != typeid(Skeleton))
        Creature::msg_hurt(damage, from, kind);
}

// Enters a state: the animation blend comes from the skeleton's kind (f3C8) in skeletonResMap, 13 entries per kind.
void Skeleton::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    flags64 &= ~0x200LL;
#define RES(k) ((AnimationHeader *)skeletonResMap[f3C8 * 13 + (k)].anim)
    switch (newState) {
    case 0:
        animAddTransitionTo(&animation, RES(8), 0.1f, 3);
        f100 = stunStart + 0xB4;
        break;
    case 1:
        animAddTransitionTo(&animation, RES(10), 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        animAddTransitionTo(&animation, RES(13), 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, RES(5), 0.1f, 3);
        break;
    case 15:
        animAddTransitionTo(&animation, RES(5), 0.1f, 3);
        f100 = stunStart + 0x78;
        flags64 |= 0x200LL;
        break;
    case 6:
        animAddTransitionTo(&animation, RES(5), 0.1f, 3);
        animAddOneShot(&animation, ((AnimationHeader *)skeletonResMap[(eRand() & 1) + 1 + f3C8 * 13].anim), 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20 + 20;
        break;
    case 13:
        animAddTransitionTo(&animation, RES(5), 0.1f, 3);
        animAddOneShot(&animation, RES(3), 0.1f, 0.1f, 0x808);
        f100 = eRand() % 20 + 20;
        break;
    case 14:
        animAddTransitionTo(&animation, RES(7), 0.1f, 3);
        animAddOneShot(&animation, ((AnimationHeader *)skeletonResMap[(eRand() & 1) + 1 + f3C8 * 13].anim), 0.1f, 0.1f, 0x808);
        f100 = 1;
        break;
    case 9:
        animAddTransitionTo(&animation, RES(8), 0.1f, 3);
        break;
    case 8:
        if (state == 9) {
            newState = state;
            break;
        }
        if (flags64 & 0x200)
            animAddOneShot(&animation, RES(4), 0.1f, 0.1f, 0x10);
        else
            animAddOneShot(&animation, RES(6), 0.1f, 0.1f, 0x10);
        break;
    case 10:
        flags |= 0x4002;
        flags64 |= 0x20000000000LL;
        dropItem(8);
        if (!(flags64 & 0x1000000))
            dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.6f, 0.25f, "bonechip");
        objectAddToDeleteList(this);
        death();
        break;
    }
    state = newState;
}
