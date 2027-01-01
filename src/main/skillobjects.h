// The objects that the skills put into the world: arrows, bolts, clouds, storms (one unit main/Skill... for each). The spells are in
// spells.h; HolyBolt, GroundPoundEffect, ShockProjectile, FrostStormSpell and other objects are in gameobject.h.
// A destructor is declared where the game has one that was written out; the others are the compiler's.
#ifndef SKILLOBJECTS_H
#define SKILLOBJECTS_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobject.h"
#include "skillbase.h"
#include "diseasecloud.h"
#include "frostshard.h"
#include "hammerofwrath.h"
#include "holystrike.h"
#include "poisonrain.h"
#include "rainoffirespell.h"
#include "shockoffrost.h"

void objectAddToRunList(GameObject *o);

// The arrows of the ranger.
class FireArrowProjectile : public Projectile {
public:
    Point3 vel;                 // 0x54
    int done;                   // 0x60: how it ended, 0 while it flies
    short heading;              // 0x64 (not GameObject's)
    int age;                    // 0x68: frames in flight
    int level;                  // 0x6C: the rank of the skill
    Light light;                // 0x70
    Skill *skill;               // 0xAC
    FireArrowProjectile(Point3 at, short h, GameObject *caster, int level, Skill *skill);
    void msg_run();
    void msg_collision(GameObject *other);
    void terminate(int hit);
    void msg_draw();
};

class ColdArrowProjectile : public Projectile {
public:
    Point3 vel;                 // 0x54
    int done;                   // 0x60: how it ended, 0 while it flies
    short heading;              // 0x64 (not GameObject's)
    int level;                  // 0x68: the rank of the skill
    int age;                    // 0x6C: frames in flight
    Light light;                // 0x70
    Skill *skill;               // 0xAC
    ColdArrowProjectile(Point3 at, short h, GameObject *caster, int level, Skill *skill);
    void msg_run();
    void msg_collision(GameObject *other);
    void terminate(int hit);
    void msg_draw();
};

class PoisonArrowProjectile : public Projectile {
public:
    Point3 vel;                 // 0x54
    int done;                   // 0x60: how it ended, 0 while it flies
    short heading;              // 0x64 (not GameObject's)
    int level;                  // 0x68: the rank of the skill
    int age;                    // 0x6C: frames in flight
    Light light;                // 0x70
    Skill *skill;               // 0xAC
    PoisonArrowProjectile(Point3 at, short h, GameObject *caster, int level, Skill *skill);
    void msg_run();
    void msg_collision(GameObject *other);
    void terminate(int hit);
    void msg_draw();
};

class MultiFireProjectile : public Projectile {
public:
    Point3 vel;                 // 0x54
    int done;                   // 0x60: how it ended, 0 while it flies
    short heading;              // 0x64 (not GameObject's)
    int level;                  // 0x68: the rank of the skill
    int age;                    // 0x6C: frames in flight
    Skill *skill;               // 0x70
    int trail;                  // 0x74
    MultiFireProjectile(Point3 at, short h, GameObject *caster, int level, Skill *skill);
    void msg_run();
    void msg_collision(GameObject *other);
    void terminate(int hit);
    void msg_draw();
};

class ExplodeArrowProjectile : public Projectile {
public:
    Point3 vel;                 // 0x54
    int done;                   // 0x60: how it ended, 0 while it flies
    short heading;              // 0x64 (not GameObject's)
    int level;                  // 0x68: the rank of the skill
    int age;                    // 0x6C: frames in flight
    Skill *skill;               // 0x70
    ExplodeArrowProjectile(Point3 at, short h, GameObject *caster, int level, Skill *skill);
    void msg_run();
    void msg_collision(GameObject *other);
    void terminate(int hit);
    void msg_draw();
};

class DiseaseBolt : public Projectile {
public:
    ListHead source;            // 0x54: the caster
    ListHead target;            // 0x58: the creature it homes in on
    Skill *skill;               // 0x5C
    short rank;                 // 0x60: of the skill
    Point3 vel;                 // 0x64
    int endFrame;               // 0x70
    int f74;
    bool spent;                 // 0x78: it has hit something
    DiseaseBolt(short heading, int rank, Point3 at, GameObject *caster, Skill *skill);
    void msg_run();
    void msg_collision(GameObject *other);
    void msg_draw();
};

// A piece of the trail that SpellDiseaseTrail lays, from pos to end.
class DiseaseTrail : public GameObject {
public:
    Point3 end;                 // 0x4C
    int endFrame;               // 0x58
    ListHead source;            // 0x5C: the caster
    int rank;                   // 0x60
    Skill *skill;               // 0x64
    DiseaseTrail(int rank, Point3 pos, Point3 dir, GameObject *owner, Skill *skill);
    void msg_run();
};

class DarknessProjectile : public GameObject {
public:
    Point3 vel;                 // 0x4C
    Light light;                // 0x58
    int life;                   // 0x94: frames left
    int rank;                   // 0x98
    int flying;                 // 0x9C
    char settled;               // 0xA0: it has found somebody and stays over him
    ListHead target;            // 0xA4
    ListHead caster;            // 0xA8
    Skill *skill;               // 0xAC
    DarknessProjectile(Point3 at, Point3 dir, Skill *skill, int rank, GameObject *caster);
    void msg_run();
};

// A flare that falls from a FireStorm.
class FireStormFlare : public GameObject {
public:
    int power;                  // 0x4C
    float size;                 // 0x50
    Skill *skill;               // 0x54
    int landed;                 // 0x58: it is on the ground, and only its ring of fire is left
    short ring;                 // 0x5C: how far the fire has spread from where it landed
    short f5E;
    Point3 motion;              // 0x60
    int endFrame;               // 0x6C: the frame the flare dies
    FireStormFlare(Point3 at, Point3 vel, int owner, Skill *skill, float scale);
    void msg_draw();
    void msg_run();
};

class FireStorm : public GameObject {
public:
    ListHead source;            // 0x4C: the caster
    Light light;                // 0x50
    int rank;                   // 0x8C
    Skill *skill;               // 0x90
    int endFrame;               // 0x94
    int wait;                   // 0x98: frames before the first strike
    int f9C;
    float grown;                // 0xA0: how far it has grown
    int sound;                  // 0xA4
    FireStorm(int rank, GameObject *owner, Point3 at, Skill *skill);
    virtual ~FireStorm();
    void msg_run();
};

// One of the flares of SpellFireFlares.
class FireFlare : public GameObject {
public:
    Creature *caster;           // 0x4C
    int rank;                   // 0x50
    Skill *skill;               // 0x54
    int hidden;                 // 0x58: it has hit something, and only its ring of fire is left
    short angle;                // 0x5C: round the caster
    short ring;                 // 0x5E: how far the ring has got
    Point3 hitPos;              // 0x60: where it hit
    FireFlare(Point3 at, int rank, Creature *caster, Skill *skill, short angle);
    void msg_draw();
    void msg_run();
};

class BlindingLightEffect : public GameObject {
public:
    int endFrame;               // 0x4C: the frame the light goes out
    int reach;                  // 0x50
    BlindingLightEffect(Point3 at, int rank, Creature *caster, Skill *skill);
    void msg_run();
};

#endif
