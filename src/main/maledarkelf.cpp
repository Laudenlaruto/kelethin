// main/MaleDarkElf
#include "../ptrint.h"
#include "monsters.h"
#include "fx.h"
#include "attribute.h"

void MaleDarkElf::initMiniboss() { miniboss = (eRand() & 0xF) + 1; }

// Saves the creature, then the elf's own words.
int MaleDarkElf::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = f3C0;
    buf += 4;
    *(int *)buf = f3C4;
    buf += 4;
    *(int *)buf = f3C8;
    buf += 4;
    *(int *)buf = f458;
    buf += 4;
    *(int *)buf = *(int *)&fD0;
    buf += 4;
    return buf - start;
}

// Reads them back and sets its type again.
int MaleDarkElf::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    int t = *(int *)(buf - 4);
    buf += 4;
    f3C0 = t;
    f3C4 = *(int *)(buf - 4);
    buf += 4;
    f3C8 = *(int *)(buf - 4);
    buf += 4;
    f458 = *(int *)(buf - 4);
    buf += 4;
    *(int *)&fD0 = *(int *)(buf - 4);
    initType(1);
    return buf - start;
}


void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws it (the weapon effect of its attacks first while f3C4 is set), then the weapons of f3C4, f3C8 and f458 on top.
void MaleDarkElf::msg_draw()
{
    if (f3C4)
        fxRunWeapon(&attack, (_modelHeader *)resources[f3C4].anim, &fxState, pos, heading,
                    (_modelHeader *)resources[1].anim, (AnimationState *)&animation, 0.5f,
                    state == 6 || state == 13 || state == 14, 0, 1.0f, 0);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (f3C4)
        modelDrawAttachment((_modelHeader *)resources[f3C4].anim, (_texture *)resources[f3C4 + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    if (f3C8)
        modelDrawAttachment((_modelHeader *)resources[f3C8].anim, (_texture *)resources[f3C8 + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    if (f458)
        modelDrawAttachment((_modelHeader *)resources[f458].anim, (_texture *)resources[f458 + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
}

// With its weapon up (f458), an elf walking or running (state 3 or 5) turns to fight (state 16) at an alert of kind 2 from
// within about 55 degrees of the way it faces.
void MaleDarkElf::msg_alert(int kind, float radius, Point3 where, GameObject *who)
{
    if (kind == 2) {
        if (f458 != 0) {
            if (state == 3 || state == 5) {
                if (who) {
                    int r = iatan2(who->pos.y - pos.y, who->pos.x - pos.x);
                    if ((unsigned)(r - heading + 0x270F) < 0x4E1F)
                        setState(16);
                }
            }
        }
    }
}

#include "player.h"

// Sets the parameters of its type, then the attribute its variant gives to its attacks.
void MaleDarkElf::initType(bool flag)
{
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, !flag);
    glowType = 0;
    switch (f3C0) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        break;
    case 5:
        resist[2] = 0.2f;
        break;
    }
    item::description *d = &attack;
    clearAttributes(d);
    switch ((ptrint)fD0) {
    case 1:
        if (f3C0 == 0) {
            glowType = 3;
        } else {
            {
                int base = skills[26]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x17, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 4;
        }
        break;
    case 2:
        if (f3C0 == 0)
            glowType = 2;
        else
            glowType = 8;
        break;
    case 3:
        if (f3C0 == 0) {
            glowType = 2;
        } else {
            fD4 = 1;
            glowType = 8;
        }
        break;
    case 4:
        if (f3C0 == 0) {
            glowType = 4;
        } else if (f3C0 == 1) {
            {
                int base = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x16, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 3;
        } else if (f3C0 == 2) {
            {
                int base = skills[12]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x18, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 1;
        } else if (f3C0 == 3) {
            {
                int base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x15, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 2;
        }
        break;
    case 5:
        if (f3C0 == 0)
            glowType = 8;
        break;
    }
    flags64 &= ~(0x36LL << 32);
    if (chunkSet & 0x4112E6B)
        flags64 |= 0x8000LL << 21;
    else if (chunkSet & 0xD100)
        flags64 |= 0x8000LL << 22;
    else if (chunkSet & 0x1A00014)
        flags64 |= 0x8000LL << 19;
    else
        flags64 |= 0x8000LL << 18;
}

extern GameObject::resourceMap mDarkElfResourceMap[];
int strticmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);

// Placed from the level: picks its type from the kind name, then its look, weapon, parameters and animation.
MaleDarkElf::MaleDarkElf(Point3 pos, short heading, char **tags, char *kind)
    : Creature(pos, heading, mDarkElfResourceMap, 10.0f, tags)
{
    c28 = 0x14;
    turnSpeed = 1.2f;
    radius = 15.0f;
    createdFrame = frameNm;
    species = 9;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f3C0 = eRand() % 6;
    if (!strticmp(kind, "maledarkelfarcher"))
        f3C0 = 0;
    else if (!strticmp(kind, "maledarkelfspear"))
        f3C0 = 1;
    else if (!strticmp(kind, "maledarkelfsoldier"))
        f3C0 = 2;
    else if (!strticmp(kind, "maledarkelfknight"))
        f3C0 = 3;
    else if (!strticmp(kind, "maledarkelfstar"))
        f3C0 = 4;
    else if (!strticmp(kind, "maledarkelfassassin"))
        f3C0 = 5;
    chunkSet = 0;
    f3C4 = 0;
    f3C8 = 0;
    f458 = 0;
    fD0 = 0;
    switch (f3C0) {
    case 0:
        chunkSet = (1 << (eRand() & 3)) | 0x8000000;
        f3C4 = 0x40;
        if ((float)(int)eRand() * 0.0000152587890625f < 0.1f)
            *(int *)&fD0 = eRand() % 5 + 1;
        break;
    case 1:
        chunkSet = 1 << (eRand() % 6 + 4);
        f3C4 = 0x34;
        if ((float)(int)eRand() * 0.0000152587890625f < 0.1f)
            *(int *)&fD0 = (eRand() & 3) + 1;
        break;
    case 2:
        chunkSet = 1 << (eRand() % 5 + 0x10);
        f3C4 = 0x3E;
        f458 = eRand() % 3 * 2 + 0x2E;
        if ((float)(int)eRand() * 0.0000152587890625f < 0.1f)
            *(int *)&fD0 = (eRand() & 3) + 1;
        break;
    case 3:
        chunkSet = 1 << (eRand() % 6 + 0xA);
        f3C4 = 0x3A;
        if ((float)(int)eRand() * 0.0000152587890625f < 0.1f)
            *(int *)&fD0 = (eRand() & 3) + 1;
        break;
    case 4:
        chunkSet = 1 << (eRand() % 6 + 0x15);
        f3C4 = 0x36;
        f3C8 = 0x38;
        break;
    case 5:
        chunkSet = 1 << (eRand() % 6 + 0x15);
        f3C4 = 0x3E;
        f3C8 = 0x3C;
        if ((float)(int)eRand() * 0.0000152587890625f < 0.1f)
            *(int *)&fD0 = eRand() % 3 + 1;
        break;
    }
    initType(0);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    setState(0);
    objectAddToSlowRunList(this);
    setAnimEventFlags(0x13, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x14, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x15, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xD, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xE, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xF, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x1C, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x1D, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x22, 0.2f, 1, 1.1f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xB, 0.5f, 2, 0.6f, 4, 1.0f, 1, 0.0f, 0);
    setAnimEventFlags(0xC, 0.2f, 2, 0.6f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(3, 0.1f, 1, 0.2f, 1, 0.4f, 1, 0.0f, 0);
    setAnimEventFlags(4, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x26, 1.0f, 0x10, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x28, 1.0f, 0x10, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x2A, 1.0f, 0x10, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x2C, 1.0f, 0x10, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animAddToEnd(AnimationState *a, AnimationHeader *h, int mode);
void animGlobalSync(AnimationState *a);
void objectAddToRunList(GameObject *o);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);
void *blockAlloc(int size);

// The elf's states: standing (0), wandering (1), fleeing (3), the attacks (5, 6, 13 to 16), walking (7), the flinch (8),
// idle (9) and death (10: its treasure and what it holds drop). Each weapon (f3C0) has its own animations.
void MaleDarkElf::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    flags64 &= ~0x200;
    switch (newState) {
    case 0:
        if (f3C0 == 4 || f3C0 == 5) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 3);
        } else if (f3C0 == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 3);
        } else if (f3C0 == 2) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[24].anim, 0.1f, 3);
        } else if (f3C0 == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[31].anim, 0.1f, 3);
        } else if (f3C0 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[36].anim, 0.1f, 3);
        }
        f100 = stunStart + eRand() % 60 + 120;
        break;
    case 1:
        resetRouting();
        wanderTarget = Point3(getSmartRandomDestination(200));
        if (f3C0 == 2 || f3C0 == 3 || f3C0 == 4) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[27].anim, 0.1f, 0x803);
        } else if (f3C0 == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[33].anim, 0.1f, 0x803);
        } else if (f3C0 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[37].anim, 0.1f, 0x803);
        }
        animGlobalSync(&animation);
        break;
    case 7:
        resetRouting();
        f100 = stunStart + 120;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[26].anim, 0.1f, 0x803);
        break;
    case 3:
        flags64 &= ~0x8000000;
        homeRadius = 1000.0f;
        resetRouting();
        if (f3C0 == 2 || f3C0 == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[26].anim, 0.1f, 0x803);
        } else if (f3C0 == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[32].anim, 0.1f, 0x803);
        } else if (f3C0 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[37].anim, 0.1f, 0x803);
        } else if (f3C0 == 4 || f3C0 == 5) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0x803);
        }
        animGlobalSync(&animation);
        break;
    case 5:
        if (f3C0 == 2) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[22].anim, 0.1f, 3);
        } else if (f3C0 == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
        } else if (f3C0 == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[31].anim, 0.1f, 3);
        } else if (f3C0 == 5) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        } else if (f3C0 == 4) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 3);
        }
        break;
    case 16:
        if (f3C0 == 2) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[22].anim, 0.1f, 3);
        } else if (f3C0 == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
        } else if (f3C0 == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[31].anim, 0.1f, 3);
        } else if (f3C0 == 5) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        } else if (f3C0 == 4) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 3);
        }
        flags64 |= 0x200;
        f100 = stunStart + 120;
        break;
    case 6:
        if (f3C0 == 2) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[22].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[19 + eRand() % 3].anim, 0.1f, 0.1f, 0x808);
        } else if (f3C0 == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[13 + (unsigned short)(eRand() % 3)].anim, 0.1f, 0.1f, 0x808);
        } else if (f3C0 == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[31].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[28 + (eRand() & 1)].anim, 0.1f, 0.1f, 0x808);
        } else if (f3C0 == 5) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[3 + (eRand() & 1)].anim, 0.1f, 0.1f, 0x808);
        } else if (f3C0 == 4) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[3 + (eRand() & 1)].anim, 0.1f, 0.1f, 0x808);
        }
        f100 = eRand() % 20;
        break;
    case 13:
    case 14:
    case 15:
        if (newState == 15) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[36].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[34].anim, 0.1f, 0.1f, 0x808);
        } else {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 3);
            if (newState == 13)
                animAddOneShot(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 0.1f, 0x808);
            else
                animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0.1f, 0x808);
        }
        f100 = eRand() % 15;
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9) {
            newState = state;
        } else if (flags64 & 0x200) {
            if (f3C0 == 3) {
                animAddOneShot(&animation, (AnimationHeader *)resources[17].anim, 0.1f, 0.1f, 0x10);
            } else if (f3C0 == 2) {
                animAddOneShot(&animation, (AnimationHeader *)resources[23].anim, 0.1f, 0.1f, 0x10);
            } else {
                animAddOneShot(&animation, (AnimationHeader *)resources[25].anim, 0.1f, 0.1f, 0x10);
            }
        } else {
            if (f3C0 == 1) {
                animAddOneShot(&animation, (AnimationHeader *)resources[30].anim, 0.1f, 0.1f, 0x10);
            } else if (f3C0 == 0) {
                animAddOneShot(&animation, (AnimationHeader *)resources[35].anim, 0.1f, 0.1f, 0x10);
            } else {
                animAddOneShot(&animation, (AnimationHeader *)resources[25].anim, 0.1f, 0.1f, 0x10);
            }
        }
        break;
    case 9:
        if (f3C0 == 4 || f3C0 == 5) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 3);
        } else if (f3C0 == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 3);
        } else if (f3C0 == 2) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[24].anim, 0.1f, 3);
        } else if (f3C0 == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[31].anim, 0.1f, 3);
        } else if (f3C0 == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[36].anim, 0.1f, 3);
        }
        break;
    case 10:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[38 + (eRand() & 3) * 2].anim, 0.1f, 6);
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.8f, 0.6f, 2.0f, 0.25f, 0);
        if (!(flags & 2)) {
            if (f3C4) {
                Point3 held = pos;
                Point3 dir;
                modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, (short)(heading - 0x4000), &animation, 0, &held,
                                          &dir, 1.0f);
                int drawFlags = (f3C4 == 0x34 || f3C4 == 0x40) ? 0x2001 : 0x4001;
                PhProp *prop = (PhProp *)blockAlloc(sizeof(PhProp));
                if (prop)
                    new (prop) PhProp(held, (char *)resources[0].id, (char *)resources[f3C4].id, (char *)resources[f3C4 + 1].id, 1,
                                      drawFlags, 0, speedScale);
                f3C4 = 0;
            }
            if (f3C8) {
                Point3 held = pos;
                Point3 dir;
                modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, (short)(heading - 0x4000), &animation, 1, &held,
                                          &dir, 1.0f);
                PhProp *prop = (PhProp *)blockAlloc(sizeof(PhProp));
                if (prop)
                    new (prop) PhProp(held, (char *)resources[0].id, (char *)resources[f3C8].id, (char *)resources[f3C8 + 1].id, 1,
                                      0x4001, 0, speedScale);
                f3C8 = 0;
            }
            if (f458) {
                Point3 held = pos;
                Point3 dir;
                modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, (short)(heading - 0x4000), &animation, 2, &held,
                                          &dir, 1.0f);
                PhProp *prop = (PhProp *)blockAlloc(sizeof(PhProp));
                if (prop)
                    new (prop) PhProp(held, (char *)resources[0].id, (char *)resources[f458].id, (char *)resources[f458 + 1].id, 1,
                                      0x4001, 0, speedScale);
                f458 = 0;
            }
        }
        death();
        break;
    }
    state = newState;
}
