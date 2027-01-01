// Unit main/Innoruuk: only the parts the decompiled functions use so far.
#ifndef INNORUUK_H
#define INNORUUK_H

#include "gameobject.h"
#include "creature.h"

extern _texture *haloTexture5;

class Skill;
struct AnimationHeader;

class HateSoul : public Projectile {
public:
    int startFrame;             // 0x54: the frame it began in
    Point3 dir;                 // 0x58
    Light light;                // 0x64
    int turnsBack;              // 0xA0: its heading falls instead of rising
    int lit;                    // 0xA4: its light follows it
    int trail;                  // 0xA8: its trail
    HateSoul(Point3 pos, Point3 dir, int h, int unused, int a);
#if defined(NONMATCHING) && !defined(HATESOUL_RUN)     // the old draft
    void msg_run();
#endif
#if defined(HATESOUL_RUN) && !defined(FAYDARK_PC)  // hatesoulrun.cpp
    ~HateSoul();                // keeps the destructor and the type_info in their own files
    void msg_run();
#elif defined(FAYDARK_PC)
    void msg_run();
#endif
};

class HateBeam : public GameObject {
public:
    ListHead segments;          // 0x4C
#ifdef HATEBEAM_RUN             // hatebeamrun.cpp
    int beams[3];               // 0x50: the lightning of the left hand
    int beams2[3];              // 0x5C: of the right hand
#else
    char pad50[0x68 - 0x50];
#endif
    Light light;                // 0x68
    Skill *skill;               // 0xA4
    int f_A8;                   // 0xA8
    int endFrame;               // 0xAC
    HateBeam(int a, Point3 from, Point3 to, Creature *target, Skill *skill);
    ~HateBeam();
    void msg_run();
};

class HateProjectile : public GameObject {
public:
    Skill *skill;               // 0x4C
    ListHead candidates;       // 0x50: the objects the shock may jump to (node object at 0xC)
    ListHead chain;             // 0x54: the objects the shock already went through (node object at 0xC)
    int endFrame;               // 0x58: the frame the shock ends on
    int f5C;                    // 0x5C
#if defined(HATEPROJECTILE_RUN) || defined(FAYDARK_PC)        // hateprojectilerun.cpp
    int sound;                  // 0x60
    char pad64[0x124 - 0x64];
    int lightning[8];           // 0x124: the lightning bolts between the objects of the chain (-1 = not yet)
#else
    char pad60[0x144 - 0x60];
#endif
    Light light;                // 0x144
    char f180;                  // 0x180
    char f181;                  // 0x181
    signed char maxChain;       // 0x182: how many jumps it may make (0 for a single one)
    signed char chainCount;   // 0x183: the jumps made so far
    float range;                // 0x184: the squared distance a jump may cover
    ListHead hits;              // 0x188
    AnimationHeader *anim;      // 0x18C
    HateProjectile(Point3 pos, short h, GameObject *parent, Skill *skill, int a, AnimationHeader *anim);
    int alreadyChained(GameObject *o);
    void buildShockChainList(Point3 *from);
    void msg_draw();
#if defined(HATEPROJECTILE_RUN) || defined(FAYDARK_PC)
    void msg_run();
#endif
};

#endif
