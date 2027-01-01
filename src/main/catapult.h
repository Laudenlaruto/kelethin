// Catapult (main/Catapult): it throws bombs of fire.
#ifndef CATAPULT_H
#define CATAPULT_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobjectbase.h"
#include "animationstate.h"

class Catapult : public GameObject {
public:
    signed char active;         // 0x4C: objectActiveProcessing result
    char pad4D;
    signed char loaded;         // 0x4E: a bomblet is held
    char pad4F;
    char *script;               // 0x50: script started when firing
    signed char fired;          // 0x54
    signed char animating;      // 0x55
    signed char hidden;         // 0x56: "hide" tag, no blockers around it
    signed char disabled;       // 0x57
    GameObject *shot;           // 0x58: deleted with the catapult in a cutscene
    AnimationState4 anim;       // 0x5C
    Point3 attach;             // 0xE4: where the bomblet is held
    float speed;                // 0xF0: launch speed
    int delay;                  // 0xF4: frames before it acts
    ListHead targets;           // 0xF8: nodes whose objects are deleted with it
    ~Catapult();
    AnimationState *animState() { return &anim; }
    Catapult(Point3 pos, short heading, char **tags);
    void msg_run();
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_draw();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_trigger(int id);
};

#endif
