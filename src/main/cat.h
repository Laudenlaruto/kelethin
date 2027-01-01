// Cat (main/Cat): a Creature with a run/walk animation blend and a turn lean.
#ifndef CAT_H
#define CAT_H

#include "creature.h"

class Cat : public Creature {
public:
    int skin;                   // 0x3C0: index of the texture in resources[2...]
    int running;                // 0x3C4: 1 while in the run state
    int f3C8;                   // 0x3C8
    int f3CC;                   // 0x3CC
    int leanInt;                // 0x3D0: lean as fixed point
    float lean;                 // 0x3D4
    float leanVel;              // 0x3D8

    Cat(Point3 pos, short heading, char **tags);
    void setState(int newState);
    GameObject *clone();
    void msg_run();
    int readyToSwitch();
    void addTurnAnimation();
    void subTurnAnimation();
    void msg_collision(GameObject *other);
    void msg_draw();
    void switchToWalk();
    void switchToRun();
};

void animAddHairy(AnimationState *a, AnimationHeader *h, float f0, float f1, float f2, float f3, float f4, int mode);

extern GameObject::resourceMap catResourceMap[];
void objectAddToSlowRunList(GameObject *o);

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);

#endif
