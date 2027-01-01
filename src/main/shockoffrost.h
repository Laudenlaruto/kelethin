// The frost bolt (unit main/SkillShockOfFrost).
#ifndef SHOCKOFFROST_H
#define SHOCKOFFROST_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "projectile.h"
#include "lightstruct.h"

class Skill;

class ShockOfFrost : public Projectile {
public:
    ListHead source;            // 0x54: the caster, linked
    Light light;                // 0x58
    short rank;                 // 0x94
    int tilt;                   // 0x98: turns the model (msg_draw uses the low half)
    Point3 vel;                 // 0x9C
    Point3 spark1;              // 0xA8: two places that circle around the bolt, where sparks come from
    Point3 spark2;              // 0xB4
    int stop;                   // 0xC0: frame it expires
    int hit;                    // 0xC4: it has met something
    Skill *skill;               // 0xC8
    GameObject *last;           // 0xCC: what it touched last
    ~ShockOfFrost();            // first: the key function (shockoffrostdtor.cpp)
    ShockOfFrost(Point3 at, short heading, int rank, GameObject *caster, Skill *skill);
    void msg_run();
    void msg_collision(GameObject *other);
    void msg_draw();
};

#endif
