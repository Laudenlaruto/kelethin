// Unit main/Container: the Timer object (kept out of gameobject.h, whose edits disturb other units).
#ifndef TIMER_H
#define TIMER_H

#include "gameobject.h"

class Timer : public GameObject {
public:
    int framesLeft;             // 0x4C: frames left
    int on;                     // 0x50: what it was triggered with, handed to its actions
    Timer(Point3 pos, char **tags);
    GameObject *clone();
    void msg_run();
    void msg_trigger(int id);
};

#endif
