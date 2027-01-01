// Unit main/LavaMonster.
#include "monsters.h"
#include "lavamonster.h"
#include "player.h"
#include "attribute.h"
#include "vec.h"
#include "insphere.h"

void modelSetShadowScale(float scale);
void lightSetColorScale(float r, float g, float b);
void modelResetOptionalParams(void);
void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws the lava monster at its brightness (its shadow twice as big), with the second model on its back while it has one.
// (The fields are named f3C0 / f3C8 like Gnome's in monsters.h; they can get real names now that Creature::msg_poke,
// which other names there used to make 8 bytes longer, is in creaturepoke.cpp.)
void LavaMonster::msg_draw()
{
    modelSetShadowScale(2.0f);
    lightSetColorScale(f3C8, f3C8, f3C8);
    _modelHeader *model = getModel();
    _drawRecord *rec = draw(model, getTexture(), 0);
    if (f3C0)
        modelDrawAttachment((_modelHeader *)resources[28].anim, (_texture *)resources[29].anim, 0, getModel(), rec, -1, -1, 0);
    modelResetOptionalParams();
}

void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void matRot(Matrix34 *m, int axis, short angle);

// Draws the bomb tumbling about its x axis, turned to its heading.
LavaBomb::LavaBomb(_modelHeader *model, _texture *tex, Point3 at, Point3 dir, int h, Creature *owner,
                   AnimationHeader *anim, int a, int b, int c, int d, int e)
    : MissileWeapon(0, model, tex, at, dir, h, owner, 0, 0, a, b, c, d, e, 1, 0)
{
    f1C8 = anim;
}

void LavaBomb::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading);
    matRot(&mat, 0, f1C4);
    modelDraw(model, texture, 3, pos, &mat, 0, -1, 0, 0);
}

// Burns what it hits unless that is of its owner's kind, and remembers in result that it has gone off.
void LavaBomb::msg_collision(GameObject *other)
{
    if ((signed char)result != 0)
        return;
    {
        GameObject *owner = 0;
        if (this->owner.first)
            owner = (GameObject *)((__listNode *)this->owner.first)->object;
        int hit = 0;
        if (!owner || typeid(*other) != typeid(*owner)) {
            item::description d;
            setAttribute(&d, 0x15, damageMin, damageMax, 0);
            hit = gameAttackResolver(other, this, 0.0f, 0.0f, skill, fDC, fE0, 0x20, &d, false);
        }
        if (hit == 1)
            result = hit;
        else
            result = 2;
    }
}

// Reads the flag that gives its attacks attribute 0x15, with a power scaled by the difficulty and some random spread.
int LavaMonster::msg_load(char *buf)
{
    char *start = buf;
    item::description *d = &attack;
    buf += Creature::msg_load(buf);
    buf += 4;
    int flag = *(int *)(buf - 4);
    clearAttributes(d);
    if (flag) {
        int base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
        float range = (float)base * 0.2f;
        setAttribute(d, 0x15, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
    }
    return buf - start;
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// Picks the animation of the new state; 10 dies and drops treasure.
void LavaMonster::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        if (state == 13) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.5f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.0f, 0.1f, 0x20);
        } else {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        }
        f100 = stunStart + eRand() % 0x78;
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[26].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if ((float)f3C4 < hitPoints && quiet)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.2f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[26].anim, 0.2f, 0x803);
        animGlobalSync(&animation);
        break;
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[19 + eRand() % 3].anim, 0.2f, 0.1f, 8);
        break;
    case 14:
        animAddOneShot(&animation, (AnimationHeader *)resources[17 + (eRand() & 1)].anim, 0.2f, 0.1f, 0x808);
        break;
    case 15:
        animAddOneShot(&animation, (AnimationHeader *)resources[24].anim, 0.2f, 0.1f, 0x808);
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9 || state == 15)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 0.1f, 0x10);
        break;
    case 5:
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        break;
    case 10:
        dropTreasure(pos, heading, 36.0f, 2.0f, 2.8f, 0.0f, 3.0f, 0.25f, 0);
        f41C = (unsigned short)(eRand() & 1);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[5 + f41C].anim, 0.1f, 6);
        death();
        break;
    }
    state = newState;
    if (state != 13 && state != 0)
        flags64 &= ~0x800LL;
}

extern GameObject::resourceMap lavaMonsterResourceMap[];
extern "C" int strcasecmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);
void objectUpdateInGrid(GameObject *o);

// Placed from the level; the attacks of some of them carry attribute 0x15, scaled by the difficulty.
LavaMonster::LavaMonster(Point3 pos, short heading, char **tags, char *name)
    : Creature(pos, heading, lavaMonsterResourceMap, 10.0f, tags)
{
    item::description *d = &attack;
    moveSpeed = 0;
    turnSpeed = 1.2f;
    c28 = 0x28;
    radius = 30.0f;
    flags64 |= 0x4000020800LL;
    resist[1] = -0.2f;
    createdFrame = frameNm;
    damageTaken = 0;
    active = 0;
    state = 13;
    species = 0xB;
    f3C0 = 0;
    resist[0] = 1.0f;
    speedScale = (float)(int)eRand() * 0.0000152587890625f * 0.2f + 0.9f;
    f418 = 0;
    if (!strcasecmp(name, "lb_block"))
        f418 = 1;
    setParameters(3.0f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    chunkSet = eRand() % 15;
    activeChunks = modelGetActiveChunks(getModel(), chunkSet);
    animInitState(&animation);
    if (f418 == 1) {
        state = 0;
        animAdd(&animation, (AnimationHeader *)resources[27].anim, 1);
    } else {
        state = 13;
        animAdd(&animation, (AnimationHeader *)resources[25].anim, 1);
    }
    if ((float)(int)eRand() * 0.0000152587890625f < 1.1f) {
        int base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
        float range = (float)base * 0.2f;
        setAttribute(d, 0x15, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
    }
    objectAddToSlowRunList(this);
    setAnimEventFlags(0x11, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x12, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x13, 0.5f, 1, 1.0f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x14, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x15, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x17, 1.0f, 1, 3.0f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x18, 1.0f, 1, 3.1f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 1.1f, 4, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.5f, 4, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    objectUpdateInGrid(this);
    f3C4 = (int)hitPoints / 2;
    f3C8 = 1.0f;
    finishConstruction();
}

// Writes whether its attacks carry attribute 0x15 after the creature's own state.
int LavaMonster::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = getAttribute(&attack, 0x15) != 0;
    buf += 4;
    return buf - start;
}
