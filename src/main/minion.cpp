// Unit main/Minion.
#include "creature.h"

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);

extern GameObject::resourceMap minionResourceMap[];
void objectAddToSlowRunList(GameObject *o);

// Placed from the level: sturdy (hit points 10, scaled by its parameters), slow to turn, and its animation events set up.
Minion::Minion(Point3 pos, short heading, char **tags) : Creature(pos, heading, minionResourceMap, 10.0f, tags)
{
    c28 = 0x64;
    c29 = 0x32;
    turnSpeed = 1.2f;
    radius = 45.0f;
    flags64 |= 0x220040000LL;
    createdFrame = frameNm;
    speedScale = 1.3f;
    hasWeapon = 1;
    resist[3] = 0.5f;
    resist[2] = 0.5f;
    resist[0] = 0.5f;
    resist[1] = 0.5f;
    resist[4] = 0.5f;
    moveSpeed = 0;
    damageTaken = 0;
    active = 0;
    state = 0;
    f100 = 0;
    f3D4 = 0;
    f3D8 = 0;
    setParameters(34.0f, 1.4f, 2.0f, 4.2f, 10.5f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[13].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(4, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(7, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(3, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 2.0f, 1, 2.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x10, 0.7f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xF, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x11, 1.65f, 1, 0.01f, 0x40, 1.65f, 0x80, 0.0f, 0);
    setAnimEventFlags(0x13, 0.01f, 0x10, 4.0f, 0x20, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws it, then its weapon.
void Minion::msg_draw()
{
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (hasWeapon)
        modelDrawAttachment((_modelHeader *)resources[21].anim, (_texture *)resources[22].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
}

void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);

// The trigger puts it on the boss meter and starts its music.
void Minion::msg_trigger(int id)
{
    strcpy(bossMeterName, "GreaterMinion");
    bossMeterCurrent = (int)hitPoints;
    soundResetStream(0);
    soundStartMusic("mx_boss_act4_grdemon_1.vag", 0x103);
}

// The meter follows its hit points.
void Minion::msg_hurt(float damage, GameObject *from, int kind)
{
    Creature::msg_hurt(damage, from, kind);
    strcpy(bossMeterName, "GreaterMinion");
    bossMeterCurrent = (int)hitPoints;
}

void modelGetCharAttachmentMatrix(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Matrix34 *out,
                                  float scale);

// The soul rides on attachment point 0 of its model.
void Minion::getSoulAttachMatrix(Matrix34 *out)
{
    modelGetCharAttachmentMatrix((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, out, speedScale);
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

#define MINION_RES(n) ((AnimationHeader *)resources[n].anim)
#define MINION_OWNER() ((Creature *)f3C0.first->object)

// Most states also pass the matching state on to the creature at f3C0 + 0xC (14h/15h/13h/12h/17h: idle, walk, ...).
void Minion::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, MINION_RES(13), 0.3f, 3);
        if (f3C0.first)
            MINION_OWNER()->setState(0x14);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 0x78 + 0x12C;
        animAddTransitionTo(&animation, MINION_RES(20), 0.3f, 0x803);
        animGlobalSync(&animation);
        if (f3C0.first)
            MINION_OWNER()->setState(0x15);
        break;
    case 3:
        if (state != 3 && state != 6 && state != 0x11 && state != 0x12 && state != 0x13) {
            animAddTransitionTo(&animation, MINION_RES(20), 0.3f, 0x803);
            animGlobalSync(&animation);
        }
        if (f3C0.first)
            MINION_OWNER()->setState(0x15);
        break;
    case 5:
        animAddTransitionTo(&animation, MINION_RES(13), 0.1f, 3);
        if (f3C0.first)
            MINION_OWNER()->setState(0x14);
        break;
    case 14:
        animAddOneShot(&animation, MINION_RES(15), 0.1f, 0.1f, 0x810);
        break;
    case 6:
        animAddOneShot(&animation, MINION_RES(4 + (eRand() & 1)), 0.1f, 0.1f, 0x808);
        f3D0 = 0;
        f3CC = newState;
        break;
    case 17:
        animAddOneShot(&animation, MINION_RES(6), 0.1f, 0.1f, 0x808);
        f3D0 = 0;
        f3CC = newState;
        break;
    case 18:
        animAddOneShot(&animation, MINION_RES(7), 0.1f, 0.1f, 0x808);
        f3D0 = 0;
        f3CC = newState;
        break;
    case 19:
        animAddOneShot(&animation, MINION_RES(3), 0.1f, 0.1f, 0x808);
        f3D0 = 0;
        f3CC = newState;
        break;
    case 13:
        animAddOneShot(&animation, MINION_RES(16), 0.1f, 0.1f, 0x808);
        if (f3C0.first)
            MINION_OWNER()->setState(0x13);
        f3D0 = 0;
        f3CC = newState;
        break;
    case 15:
        animAddOneShot(&animation, MINION_RES(17), 0.1f, 0.1f, 0x808);
        if (f3C0.first)
            MINION_OWNER()->setState(0x12);
        f3D0 = 0;
        f3CC = newState;
        break;
    case 16:
        animAddOneShot(&animation, MINION_RES(8), 0.1f, 0.1f, 0x808);
        f3D0 = 0;
        f3D4 = stunStart + eRand() % 300 + 600;
        f3CC = newState;
        break;
    case 9:
        animAddTransitionTo(&animation, MINION_RES(13), 0.1f, 3);
        break;
    case 8:
        newState = state;
        break;
    case 10:
        animAddTransitionTo(&animation, MINION_RES(18), 0.3f, 6);
        if (f3C0.first)
            MINION_OWNER()->setState(0x17);
        death();
        break;
    default:
        newState = 0;
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, MINION_RES(13), 0.3f, 3);
        if (f3C0.first)
            MINION_OWNER()->setState(0x14);
        break;
    }
    state = newState;
}
