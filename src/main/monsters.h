// Simple monster classes (main/Mermaid, main/Nightmare, main/SeaMonster): only the members decompiled so far.
#ifndef MONSTERS_H
#define MONSTERS_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "creature.h"
#include "gameobject.h"
#include "webstrand.h"
#include "linepath.h"

class Mermaid : public Creature {
public:
    void msg_draw();
    void msg_run();
    void setState(int toState);
    Mermaid(Point3 pos, short h, char **tags);
};

class Nightmare : public Creature {
public:
    Nightmare(Point3 pos, short heading, char **tags);
    ListHead f3C0;              // 0x3C0: the creature that is put back to
    void msg_draw();
    void msg_run();
    void setState(int toState);
    int turnToFace(int what, Point3 target);
};

// The monster classes below carry `padXXX` where their own fields (from 0x3C0, sizes from the clone() allocations) are
// not laid out yet; the clone() drafts in gameobject.cpp need the sizes.
class Ghoul : public Creature {
public:
    int f3C0;                   // 0x3C0: next frame the alert call may be made
    short f3C4;                 // 0x3C4: chosen strafe direction
    bool f3C8;                  // 0x3C8: it is strafing
    void msg_draw();
    GameObject *clone();
    void setState(int newState);
    void msg_run();
    void loseBodyPart(int part);
    void msg_alert(int kind, float radius, Point3 where, GameObject *who);
    Ghoul(Point3 pos, short heading, int blue, char **tags);
};

class BlackWidow : public Creature {
public:
    int f3C0;                   // 0x3C0: the frame its next web is due
    bool f3C4;
    int f3C8;
    float f3CC;                 // 0x3CC
    Web web;                    // 0x3D0
    BlackWidow(Point3 pos, short h, char **tags, char *name);
    void msg_draw();        // first: the key function
    void setState(int newState);
    GameObject *clone();
    void loseBodyPart(int part);
    void msg_run();
};

class Vampire : public Creature {
public:
    Vampire(Point3, short, char **);
    void msg_draw();
    void msg_run();
    void setState(int newState);
    GameObject *clone();
};

class Ant: public Creature {
public:
    signed char variant;        // 0x3C0: draws its second texture when set
    int f3C4;                   // 0x3C4
    signed char kind;           // 0x3C8: 1 and 2 are the glowing kinds
    float f3CC;                 // 0x3CC
    bool f3D0;                  // 0x3D0
    int f3D4;                   // 0x3D4
    int f3D8;                   // 0x3D8
    Ant(Point3 pos, short h, char **tags, char *name, char type);
    GameObject *clone();
    void msg_run();
    void msg_draw();
    int msg_load(char *buf);
    void setState(int newState);
    void loseBodyPart(int part);
    int msg_save(char *buf);
};

class AntWave : public Creature {
public:
    int f3C0;                   // 0x3C0: the frame it was made
    int f3C4;                   // 0x3C4: the frame it goes away after
    ListHead target;            // 0x3C8: the owner it chases
    AntWave(GameObject *owner, Point3 pos, short h, int duration);
    ~AntWave();
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class Badger : public Creature {
public:
    int f3C0;                   // 0x3C0: cleared by the one-shot states
    char variant;               // 0x3C4: 1 is the small kind
    Badger(Point3 pos, short heading, char **tags, int variant);
    GameObject *clone();
    void msg_draw();
    void msg_run();
    void setState(int newState);
    void msg_moveCollision(GameObject **others);
};

class Critter : public Creature {
public:
    gameLinePathState path;     // 0x3C0
    float f3F8;                 // 0x3F8: from the "turnSpeed" tag (1.0 without one)
    int f3FC;                   // 0x3FC: frames added to the wake-up time of state 1
    int f400;                   // 0x400: ... of state 0
    int f404;                   // 0x404: ... of the animation timer of states 0 and 13
    int f408;                   // 0x408: the frame at which the animation timer runs out
    _modelHeader *model;        // 0x40C
    _texture *texture;          // 0x410
    AnimationHeader *anim414;   // 0x414: the animation of states 0 and 13
    AnimationHeader *anim418;   // 0x418
    AnimationHeader *anim41C;   // 0x41C
    AnimationHeader *anim420;   // 0x420: the idle animation (state 12)
    AnimationHeader *anim424;   // 0x424
    AnimationHeader *anim428;   // 0x428: the animation of state 7; without one it attacks nothing
    AnimationHeader *anim42C;   // 0x42C
    AnimationHeader *anim430;   // 0x430
    int f434;                   // 0x434
    float lift;                 // 0x438: how far above the ground it is drawn (a dying critter rises)
    int f43C;                   // 0x43C
    Critter(char *name, Point3 pos, short heading, char **tags);
    GameObject *clone();
    void msg_collision(GameObject *other);
    void msg_draw();
    void setState(int newState);
    void msg_run();
    void specificInit(char *name, char *lump);
    int msg_load(char *buf);
    int msg_save(char *buf);
    void msg_hurt(float damage, GameObject *from, int kind);
    _modelHeader *getModel();
};

class FemaleDarkElf : public Creature {
public:
    signed char f3C0;           // 0x3C0: saved with the elf
    int f3C4;                   // 0x3C4: saved with the elf
    fxWeaponState fxState;      // 0x3C8: the weapon effect
    item::description attack;   // 0x408: the effects of its attacks
    int f450;                   // 0x450: saved with the elf
    GameObject *clone();        // first: the key function (gameobject.cpp emits the vtable, _$_ and __tf)
    void msg_run();
    void initType(bool flag);
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_alert(int kind, float radius, Point3 where, GameObject *who);
    void msg_draw();
    FemaleDarkElf(Point3 pos, short heading, char **tags, char *kind);
    void setState(int newState);
};

class FireBeetle : public Creature {
public:
    int f3C0;
    int f3C4;
    bool hovering;              // 0x3C8: (FireFly) 1 while it circles a point beside its position, 0 while it wanders
    int hoverTimer;             // 0x3CC: stunStart value at which it switches between the two
    Point3 hoverTarget;         // 0x3D0
    item::description attack;   // 0x3E0
    GameObject *clone();
    void msg_draw();
    void loseBodyPart(int part);
    void msg_moveCollision(GameObject **others);
    void setState(int newState);
    void msg_run();
    FireBeetle(Point3 at, short h, char **tags, int a);
};

class FireFly : public FireBeetle {
public:
    Light light;                // 0x428
    GameObject *clone();
    void msg_draw();
    void msg_run();
    FireFly(Point3 at, short h, char **tags);
    void setState(int newState);
    void msg_moveCollision(GameObject **others);
};

class Froglock : public Creature {
public:
    int f3C0;                   // 0x3C0: saved with the creature, cleared when its state is 10
    fxWeaponState fxState;      // 0x3C4: the weapon effect
    item::description attack;   // 0x408: the effects of its attacks
    char f450;
    char f451;
    char f452;
    void msg_draw();
    GameObject *clone();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void setState(int newState);
    void initAttackVariant();
    int bCrossingWater();
    Froglock(Point3 pos, short heading, char **tags, char *name);
    void msg_run();
};

class Gnome : public Creature {
public:
    bool f3C0;
    int f3C4;
    ListHead list3C8;           // 0x3C8: destroyed by ~Gnome
    int f3CC;
    GameObject *clone();
    void msg_moveCollision(GameObject **others);
    void msg_collision(GameObject *other);
    void initType();
    void setState(int newState);
    void msg_run();
    void msg_draw();
    Gnome(Point3 pos, short h, char **tags, char *name);
};

class GnomeNavigator : public Creature {
public:
    void msg_draw();
    void msg_run();
    void setState(int newState);
    GnomeNavigator(Point3 pos, short h, char **tags);
};

class LavaMonster : public Creature {
public:
    bool f3C0;                  // 0x3C0: draws its second model (the lava on its back) while set
    int f3C4;
    float f3C8;                 // 0x3C8: how bright it is drawn
    item::description attack;   // 0x3D0: the effects of its attacks
    bool f418;                  // 0x418: 1 for the "lb_block" variant
    int f41C;                   // 0x41C: which death animation was picked
    GameObject *clone();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_draw();
    _texture *getTexture();
    void setState(int newState);
    LavaMonster(Point3 pos, short heading, char **tags, char *name);
    _modelHeader *getModel();
    void msg_run();
    void loseBodyPart(int part);
};

class Skeleton : public Creature {
public:
    ListHead f3C0;              // 0x3C0
    ListHead f3C4;              // 0x3C4
    int f3C8;                   // 0x3C8: saved with the skeleton
    signed char f3CC;           // 0x3CC: 1 or 2, a side of the fight
    int f3D0;                   // 0x3D0: saved with the skeleton
    fxWeaponState fxState;      // 0x3D4: the weapon effect
    item::description attack;   // 0x418: the effects of its attacks
    int f460;                   // 0x460: saved with the skeleton
    bool f464;                  // 0x464
    int msg_save(char *buf);    // the key function: it keeps __tf8Skeleton in skeleton.cpp (msg_draw is in skeletondraw.cpp)
    void msg_draw();
    int msg_load(char *buf);
    void msg_alert(int kind, float radius, Point3 where, GameObject *who);
    int isEnemy(GameObject *other);
    void initType(bool flag);
    void msg_hurt(float damage, GameObject *from, int kind);
    GameObject *clone();
    void msg_run();
    Skeleton(Point3 at, short h, char **tags, char *name, int kind);
    int bIsCircular(Skeleton *a, Skeleton *b);
    void findLeader();
    void followLeader();
    void dropItem(int which);
    void setState(int newState);
};

class Skelight : public Creature {
public:
    int f3C0;                   // 0x3C0: set while it carries its sword
    int f3C4;
    fxWeaponState fxState;      // 0x3C8: the weapon effect
    item::description attack;   // 0x408: the effects of its attacks
    int f450;                   // 0x450: saved, and the difficulty its parameters are set with
    void msg_draw();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void initWeapon();
    Skelight(Point3 at, short h, char **tags, char flag, int difficulty);
    void msg_run();
    void setState(int newState);
    void dropItem(int which);
    GameObject *clone();
};

class Spider: public Creature {
public:
    int kind;                   // 0x3C0: 1 and 2 are the other two skins
    Spider(Point3 pos, short h, char **tags);
    void msg_run();
    GameObject *clone();
    void msg_draw();
    virtual float getRunSpeed();     // 0xE8
    virtual float getWalkSpeed();    // 0xF0
    void setState(int newState);
};

class CdEyeball : public Creature {
public:
    short pitch;                // 0x3C0: from the "pitch" tag
    unsigned short restHeading; // 0x3C2: it never looks more than 0x1770 away from it
    CdEyeball(Point3 pos, short heading, char **tags);
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class Teleporter : public Creature {
public:
    Teleporter(Point3 pos, short heading, char **tags);
    GameObject *clone();
    void msg_run();
    void msg_draw();
    void setState(int newState);
    void setActiveChunks();
};

class Cthulu : public Creature {
public:
    int f3C0;                   // 0x3C0
    int f3C4;                   // 0x3C4
    int f3C8;                   // 0x3C8
    int f3CC;                   // 0x3CC
    Cthulu(Point3 pos, short heading, char **tags);
    void setState(int newState);
    void msg_draw();
    void msg_moveCollision(GameObject **);
    void msg_run();
};

class SeaMonster : public Creature {
public:
    int f3C0;                   // 0x3C0: set once the boss music has been started
    void msg_draw();
    void initMiniboss();
    const char *getMinibossName();
    void setState(int newState);
    void msg_run();
    SeaMonster(Point3 pos, short h, char **tags);
    void msg_moveCollision(GameObject **others);
};

class WoodElfSoldier : public Creature {
public:
    ListHead f3C0;              // 0x3C0
    int variant;                // 0x3C4: 0 and 1 (a commander) get their own chunk set, 3 the last one
    int f3C8;                   // 0x3C8
    WoodElfSoldier(Point3 pos, short h, char **tags, char *name);
    Point3 arrowPos;            // 0x3CC
    short arrowYaw;             // 0x3D8
    int arrowActive;            // 0x3DC
    static ListHead m_commanderList[10];
    void moveArrow();
    void initType();
    void addCommander();
    void deleteCommander();
    bool bNextToEdge();
    void TurnToFaceEdge();
    void dropItem(int which);
    void msg_trigger(int id);
    WoodElfSoldier *findCommander();
    int joinCommander();
    void leaveCommander();
    int commanderValid();
    void msg_draw();
    void drawArrow();
    void setState(int newState);
    GameObject *clone();
    void msg_run();
    void msg_hurt(float damage, GameObject *from, int kind);
    Point3 FindEdgePos();
};

class Scorpion : public Creature {
public:
    signed char variant;        // 0x3C0
    Scorpion(Point3 pos, short h, char **tags);
    void setState(int newState);
    void msg_run();
    void msg_draw();
    GameObject *clone();
    void loseBodyPart(int part);
};

void modelSetShadowScale(float f);
void modelSetShadowBrightness(float f);
void modelResetOptionalParams();

class Cyclops : public Creature {
public:
    int f3C0;                   // 0x3C0: when its state 16 ends
    Cyclops(Point3 pos, short h, char **tags, int kind);
    void msg_draw();
    void initMiniboss();
    const char *getMinibossName();
    void dropItem(int which);
    void generateDust(Point3 at);
    void setState(int newState);
    GameObject *clone();
    void msg_run();
    int msg_load(char *buf);
};

class Wraith : public Creature {
public:
    signed char fade;           // 0x3C0: how faded out it is (0x62 and over: not drawn)
    int f3C4;                   // 0x3C4: a timer, set when it attacks
    ListHead list3C8;           // 0x3C8
    Wraith(Point3 pos, short h, char **tags);
    static int s_wraithCount;
    static ListHead s_rWraithList[60];
    GameObject *clone();        // first: the key function
    void initMiniboss();
    const char *getMinibossName();
    void msg_run();
    int isEnemy(GameObject *other);
    void msg_draw();
    void setState(int newState);
};

class MaleDarkElf : public Creature {
public:
    signed char f3C0;           // 0x3C0: saved with the elf
    int f3C4;                   // 0x3C4: saved with the elf
    int f3C8;                   // 0x3C8: saved with the elf
    fxWeaponState fxState;      // 0x3CC: the weapon effect
    item::description attack;   // 0x410: the effects of its attacks
    int f458;                   // 0x458: saved with the elf, passed to initType
    MaleDarkElf(Point3 pos, short heading, char **tags, char *kind);
    GameObject *clone();        // first: the key function (gameobject.cpp emits the vtable, _$_ and __tf)
    void msg_run();
    void initType(bool flag);
    void setState(int newState);
    void msg_draw();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_alert(int kind, float radius, Point3 where, GameObject *who);
    void initMiniboss();
    const char *getMinibossName();
};

class Orc : public Creature {
public:
    Point3 f3C0;
    int f3CC;                   // 0x3CC: saved with the orc
    fxWeaponState fxState;      // 0x3D0: the weapon effect
    item::description attack;   // 0x410: the effects of its attacks
    int f458;                   // 0x458: saved with the orc, passed to initType
    int f45C;                   // 0x45C: saved with the orc
    int f460;
    bool f464;                  // 0x464: cleared when it loads in state 10
    ListHead list468;           // 0x468: destroyed with the orc
    char f46C;
    resourceMap *gear;          // 0x470: the weapon and shield models
    void msg_draw();
    void msg_alert(int kind, float radius, Point3 where, GameObject *who);
    int msg_save(char *buf);
    int msg_load(char *buf);
    void initType(bool flag);
    Orc *findCommander();
    int joinCommander();
    void deleteCommander();
    void setWeapon();
    void dropItem(int which);
    void leaveCommander();
    static ListHead m_commanderList[20];
    void addCommander();
    void setState(int newState);
    int commanderValid();
    void msg_run();
    Orc(Point3 at, short h, char **tags, char *kind, char variant);
    void initMiniboss();
    const char *getMinibossName();
    GameObject *clone();
    void msg_hurt(float damage, GameObject *from, int kind);
};

class Goblin : public Creature {
public:
    Point3 f3C0;
    int f3CC;                   // 0x3CC: saved with the goblin
    int f3D0;
    char f3D4;
    ListHead f3D8;              // 0x3D8: destroyed with the goblin
    int f3DC;                   // 0x3DC: saved with the goblin
    int f3E0;                   // 0x3E0: saved with the goblin
    bool f3E4;                  // 0x3E4: has a helmet; cleared when it loads in state 10
    fxWeaponState fxState;      // 0x3E8: the weapon effect
    item::description attack;   // 0x428: the effects of its attacks
    int f470;                   // 0x470: enough others were near when it died
    float f474;
    Goblin(Point3 at, short h, char **tags, char *kind);
    void setState(int newState);
    int msg_save(char *buf);    // first: the key function (goblin.cpp emits the vtable and __tf)
    void msg_draw();
    int msg_load(char *buf);
    void msg_alert(int kind, float radius, Point3 where, GameObject *who);
    void initType(bool flag);
    void setWeapons();
    void msg_collisionWorld(Point3 where);
    void initMiniboss();
    const char *getMinibossName();
    GameObject *clone();
    void msg_moveCollision(GameObject **others);
    void dropItem(int which);
    void msg_run();
    int hasShield();
};

class SnowballSpell : public Projectile {
public:
    int roll;                   // 0x54: the boulder's spin
    Point3 dir;                 // 0x58
    int expireFrame;            // 0x64
    int life;                   // 0x68
    bool f6C;                   // 0x6C: has hit something
    SnowballSpell(Point3 pos, Point3 dir, int life, GameObject *owner);
    void msg_draw();
    void msg_run();
    void msg_collision(GameObject *other);
};

class Natasla : public Creature {
public:
    Natasla(Point3, short, char **);
    void msg_draw();
    void msg_run();
    void setState(int newState);
};

class Mummy : public Creature {
public:
    int type;                   // 0x3C0: 0-5, which kind of mummy
    int weapon;                 // 0x3C4: the weapon set from the type
    fxWeaponState fxState;      // 0x3C8: the weapon effect
    item::description attack;   // 0x408: the effects of its attacks
    int f450;
    int f454;
    int f458;
    Point3 f45C;                // 0x45C: where its enemy was last
    Mummy(Point3, short, char **, char *);
    void setWeapon();
    void dropWeapon();
    int msg_save(char *);        // first: the key function
    void runSpells(Point3);
    int msg_load(char *);
    void initType(bool);
    void setState(int);
    void initMiniboss();
    const char *getMinibossName();
    void msg_draw();
    void msg_run();
};

void P_DeleteParticleSystem(int id);

// Unit main/MummyKing: a whirl of sand that spawns a mummy once.
class DustDevil : public GameObject {
public:
    float f4C;                  // 0x4C
    int startFrame;             // 0x50: frameNm to wait for
    int particles;              // 0x54: particle system
    DustDevil(Point3 pos);
    ~DustDevil() { P_DeleteParticleSystem(particles); }  // inline: ~SpawnMummy folds it in
    void msg_run();
};

// A snake of the Mummy King's: it follows up to two objects until its time (6 seconds) runs out.
class MummySnake : public GameObject {
public:
    ListHead master;            // 0x4C: the one who sent it
    ListHead prey;              // 0x50: the one it follows
    short f54;                  // 0x54: heading
    short pad56;
    int endFrame;               // 0x58: frameNm to end at
    short f5C;                  // 0x5C: phase of the wave of its trail
    short pad5E;
    AnimationHeader *anim;      // 0x60
    MummySnake(Point3 pos, short heading, GameObject *a, GameObject *b, AnimationHeader *anim);
#if defined(MUMMYSNAKE_RUN) && !defined(FAYDARK_PC)           // mummysnakerun.cpp: keeps the destructor and the type_info in their own files
    ~MummySnake();
#endif
    void msg_run();
};

class SpawnMummy : public DustDevil {
public:
    char *f58;                  // 0x58: tag handed to the spawned mummy
    int spawned;                // 0x5C
    ListHead children;          // 0x60: the spawned object
    ListHead owner;             // 0x64: list node of the object whose death ends the spell
    SpawnMummy(Point3 pos, char *tag, GameObject *who);
    void msg_run();
};

// Unit main/UndeadKnight: the knight's afterimage (its base class and fields are not known yet).
class UndeadKnightClone : public Creature {
public:
    Point3 f3C0[64];            // 0x3C0
    Point3 f6C0[64];            // 0x6C0
    Light light;                // 0x9C0
    int f9FC;                   // 0x9FC
    char padA00[0xA40 - 0xA00];
    item::description attack;   // 0xA40
    int fA88;                   // 0xA88
    UndeadKnightClone(Point3, short, char **);
    void msg_draw();
    void setState(int newState);
    void msg_run();
};

#endif
