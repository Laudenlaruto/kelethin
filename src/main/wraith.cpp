// Unit main/Wraith.
#include "monsters.h"

void modelSetFade(char fade);
void modelResetOptionalParams();

extern GameObject::resourceMap wraithResourceMap[];
void objectAddToSlowRunList(GameObject *o);

// list3C8 is cleared twice, by its own initialiser and again after `fade`.
Wraith::Wraith(Point3 pos, short h, char **tags) : Creature(pos, h, wraithResourceMap, (float)(int)(eRand() % 14 + 4), tags)
{
    float ev = 0.3f;
    c28 = 0x14;
    moveSpeed = 140.0f;
    turnSpeed = 1.2f;
    radius = 18.0f;
    createdFrame = frameNm;
    fade = 100;
    list3C8.first = 0;
    damageTaken = 0;
    resist[3] = 1.0f;
    resist[2] = 1.0f;
    resist[4] = ev;
    active = 0;
    state = 0;
    setParameters(1.4f, 1.4f, 1.3f, 1.0f, 1.0f, 1);
    homeRadius = 600.0f;
    species = 0x10;
    flags64 |= 0x400200000LL;
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[9].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, ev, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.4f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    listOnewayLink(&s_rWraithList[s_wraithCount], LINKS(this), this);
    s_wraithCount++;
    finishConstruction();
}

// A wraith that is being fought by something else, and is much farther from it than this one, lets go of its target.
int Wraith::isEnemy(GameObject *other)
{
    int found = 0;
    if (other) {
        for (int i = 0; i < s_wraithCount; i++) {
            if (s_rWraithList[i].first) {
                Wraith *w = (Wraith *)s_rWraithList[i].first->object;
                if (w == this) {
                    found = 1;
                } else if (w->enemies.first && w->enemies.first->object == other) {
                    float near = dist2D(&pos, &other->pos);
                    float far = dist2D(&w->pos, &other->pos);
                    if (near * 3.0f < far || (near < far && found == 1)) {
                        listDestroy(&w->enemies);
                        ((Wraith *)s_rWraithList[i].first->object)->enemies.first = 0;
                    } else {
                        return 0;
                    }
                }
            }
        }
    }
    return Creature::isEnemy(other);
}

// Draws the wraith at its fade, not at all once it has faded out.
void Wraith::msg_draw()
{
    modelSetFade(fade);
    if (fade < 0x62)
        draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    modelResetOptionalParams();
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// The wraith's states: 0 idle, 1 wander, 3 walk, 5 and 9 transitions, 6, 13, 14 and 15 attacks and moves, 8 hurt (waits
// for the current move), 10 dying (drops treasure and starts the death animation).
void Wraith::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        listDestroy(&enemies);
        enemies.first = 0;
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        moveSpeed = 140.0f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        moveSpeed = 140.0f;
        if (state != 3 && state != 6 && state != 13) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
            animGlobalSync(&animation);
        }
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        break;
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
        break;
    case 13:
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 8);
        f3C4 = stunStart + eRand() % 0x78 + 0x12C;
        break;
    case 15:
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 8);
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 0x3C + 0x78;
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9) {
            newState = state;
        } else if ((state == 6 || state == 13) && (animation.status & 8)) {
            newState = state;
        } else {
            animAddOneShot(&animation, (AnimationHeader *)resources[8].anim, 0.1f, 0.1f, 0x10);
        }
        break;
    case 10:
        item::dropTreasure(pos, heading, 36.0f, 2.0f, 2.8f, 0.0f, 3.0f, 0.25f, 0, 0);
        listDestroy(&enemies);
        enemies.first = 0;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[4].anim, 0.3f, 6);
        flags |= 0x4000;
        death();
        break;
    }
    state = newState;
}
