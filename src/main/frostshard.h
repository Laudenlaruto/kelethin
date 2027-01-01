// A shard of ice that the frost bolt breaks into (unit main/SkillShockOfFrost).
#ifndef FROSTSHARD_H
#define FROSTSHARD_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "projectile.h"

class Skill;

class FrostShard : public Projectile {
public:
    ListHead source;            // 0x54: the caster, linked
    short rank;                 // 0x58
    int tilt;                   // 0x5C: turns the model (msg_draw uses the low half)
    Point3 vel;                 // 0x60
    int stop;                   // 0x6C: frame it expires
    int hit;                    // 0x70: it has hurt or met something
    Skill *skill;               // 0x74
    GameObject *target;         // 0x78: what the bolt hit; the shard spares it
    FrostShard(Point3 at, short heading, int rank, GameObject *caster, Skill *skill, GameObject *target);
#if !defined(FROSTSHARD_CTOR) || defined(FAYDARK_PC)           // frostshardctor.cpp: without a virtual function of its own the class has its destructor and type_info there
    void msg_run();
    void msg_collision(GameObject *other);
    void msg_draw();
#endif
};

#endif
