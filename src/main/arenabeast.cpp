// Unit main/Arenabeast.
#include "creature.h"

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);

void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// Each state starts its animation: the idle and wander ones with a transition, the attacks and hurts as one-shots; the
// states it can be hurt or attack in also remember themselves (f3C0) and when to leave (f100).
void Arenabeast::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 0x78 + 300;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (state != 3 && state != 6 && state != 0x12 && state != 0xE && state != 0xF)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.5f, 0x803);
        animGlobalSync(&animation);
        break;
    case 6:
    case 14:
    case 15:
    case 18:
        if (newState == 0xF)
            animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.5f, 0.5f, 8);
        else if (newState == 0xE)
            animAddOneShot(&animation, (AnimationHeader *)resources[8].anim, 0.5f, 0.5f, 8);
        else if (newState == 0x12)
            animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.5f, 0.5f, 8);
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[7].anim, 0.5f, 0.5f, 8);
        f100 = eRand() % 0x14;
        f3C0 = newState;
        break;
    case 13:
    case 16:
    case 17:
        if (newState == 0x10)
            animAddOneShot(&animation, (AnimationHeader *)resources[12].anim, 0.5f, 0.5f, 8);
        else if (newState == 0x11)
            animAddOneShot(&animation, (AnimationHeader *)resources[10].anim, 0.5f, 0.5f, 8);
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.5f, 0.5f, 8);
        f100 = eRand() % 0x14;
        f3C0 = newState;
        break;
    case 21:
    case 22:
    case 23:
        if (newState == 0x16)
            animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.5f, 0.5f, 0x808);
        else if (newState == 0x17)
            animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.5f, 0.5f, 0x808);
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[9].anim, 0.5f, 0.5f, 0x808);
        f100 = eRand() % 0x14;
        f3C0 = newState;
        f3C8 = 0;
        f3CC = 0;
        break;
    case 8:
        newState = state;
        break;
    case 5:
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.09999999404f, 3);
        break;
    case 20:
        animAddOneShot(&animation, (AnimationHeader *)resources[19].anim, 0.09999999404f, 0.09999999404f, 0x10);
        f3C4 = eRand() % 300 + stunStart + 300;
        break;
    case 19:
        animAddOneShot(&animation, (AnimationHeader *)resources[18].anim, 0.09999999404f, 0.09999999404f, 0x10);
        break;
    case 10:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.3f, 6);
        death();
        break;
    }
    state = newState;
}

extern GameObject::resourceMap arenabeastResourceMap[];
void objectAddToSlowRunList(GameObject *o);

Arenabeast::Arenabeast(Point3 pos, short h, char **tags)
    : Creature(pos, h, arenabeastResourceMap, 10.0f, tags)
{
    c28 = 0x55;
    c29 = 0x50;
    radius = 50.0f;
    resist[4] = 0.3f;
    resist[2] = 0.2f;
    speedScale = 1.0f;
    createdFrame = frameNm;
    flags64 |= 0x8801LL << 18;
    turnSpeed = 0.6f;
    moveSpeed = 0;
    damageTaken = 0;
    active = 0;
    state = 0;
    f100 = 0;
    bodyOffset = 0;
    setParameters(60.0f, 2.4f, 2.0f, 4.2f, 10.5f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[17].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(5, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(7, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xA, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xB, 0.4f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xC, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(9, 0.6f, 0x11, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(3, 0.6f, 0x10, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.6f, 0x10, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xD, 2.0f, 0x10, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    f3C4 = eRand() % 300 + stunStart + 300;
    finishConstruction();
}

// The trigger puts it on the boss meter and starts its music.
void Arenabeast::msg_trigger(int id)
{
    strcpy(bossMeterName, "ArenaBeast");
    bossMeterCurrent = (int)hitPoints;
    soundResetStream(0);
    soundStartMusic("mx_boss_act4_arenabeast_l.vag", 0x103);
}

// The meter follows its hit points.
void Arenabeast::msg_hurt(float damage, GameObject *from, int kind)
{
    Creature::msg_hurt(damage, from, kind);
    strcpy(bossMeterName, "ArenaBeast");
    bossMeterCurrent = (int)hitPoints;
}

// In its charge states (0x16, 0x17, or 0x15 while nothing is held) everything it touches that can be hurt takes a hit,
// and it remembers having hit something (f3CC).
void Arenabeast::msg_moveCollision(GameObject **others)
{
    if ((!f3CC && !f3C8 && state == 0x15) || state == 0x16 || state == 0x17) {
        for (int i = 0; others[i]; i++) {
            GameObject *o = others[i];
            if (o->flags & 0x20) {
                gameAttackResolver(o, this, (float)statA, (float)statB, 100000, 0, 0, 0x100041, 0, false);
                f3CC = 1;
            }
        }
    }
}
