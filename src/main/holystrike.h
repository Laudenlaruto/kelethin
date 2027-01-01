// The bolt of the holy strike (unit main/SkillHolyStrike).
#ifndef HOLYSTRIKE_H
#define HOLYSTRIKE_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "projectile.h"

class Skill;

class HolyStrike : public Projectile {
public:
    ListHead source;            // 0x54: the caster, linked
    ListHead targets;           // 0x58: the creatures it may hit, the best first
    short rank;                 // 0x5C
    int stop;                   // 0x60: frame it expires
    int hitFrom;                // 0x64: frame it starts to turn to its target
    Skill *skill;               // 0x68
    Point3 dir;                 // 0x6C: how it flies, 450 units a second
    int hit;                    // 0x78: it has hurt something
    int trail;                  // 0x7C
    HolyStrike(short heading, int rank, Point3 at, GameObject *caster, Skill *skill);
    void msg_run();
    void msg_collision(GameObject *other);
    void msg_draw();
};

#endif
