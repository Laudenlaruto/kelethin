// The hammer of wrath (unit main/SkillHammerOfWrath): a flying hammer of frost that fights for who called it.
#ifndef HAMMEROFWRATH_H
#define HAMMEROFWRATH_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobjectbase.h"
#include "item.h"

class Skill;

class HammerOfWrath : public GameObject {
public:
    ListHead owner;             // 0x4C: who called it
    ListHead target;            // 0x50: whom it fights
    item::description weapon;   // 0x58
    int timer;                  // 0xA0: frames in the state
    int rank;                   // 0xA4
    int lifetime;               // 0xA8
    float yaw;                  // 0xAC
    float pitch;                // 0xB0
    float roll;                 // 0xB4
    float yawSpeed;             // 0xB8
    float pitchSpeed;           // 0xBC
    float rollSpeed;            // 0xC0
    Skill *skill;               // 0xC4
    int state;                  // 0xC8: 0 hovers by its owner, 1 aims, 2 charges, 3 strikes, 4 whirls
    Point3 vel;                 // 0xCC
    Point3 spot;                // 0xD8: where it is drawn to
    virtual ~HammerOfWrath();   // first: the key function (hammerofwrathdtor.cpp)
    HammerOfWrath(Point3 at, short heading, GameObject *caster, int rank, Skill *skill);
    void msg_run();
    void msg_draw();
};

#endif
