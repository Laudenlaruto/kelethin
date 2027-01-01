// The cloud SkillPoisonRain casts (unit main/SkillPoisonRain).
#ifndef POISONRAIN_H
#define POISONRAIN_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobjectbase.h"

class Skill;
struct AnimationHeader;

class PoisonRain : public GameObject {
public:
    int stop;                   // 0x4C: frame it ends
    int start;                  // 0x50: frame it starts
    float reach;                // 0x54
    int damage;                 // 0x58
    int rank;                   // 0x5C
    Skill *skill;               // 0x60
    ListHead source;            // 0x64: the caster
    int sound;                  // 0x68
    PoisonRain(int rank, GameObject *owner, Point3 at, Skill *skill, AnimationHeader *anim);
    void msg_run();
};

#endif
