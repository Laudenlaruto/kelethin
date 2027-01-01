// Creature, the base of the monsters and players, by itself. creature.h has the monsters and the functions around it.
// Original translation unit: main/Creature (0x00108528-0x00113CE0).
#ifndef CREATUREBASE_H
#define CREATUREBASE_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobjectbase.h"
#include "typeinfo.h"
#include "item.h"
#include "animationstate.h"

struct _texture;
struct _drawRecord;
class Spell;

// Unit main/GutChunk; only its size and destructor are known.
struct FxCreatureState {
    int pad00[2];
    struct Spark {
        int pad0;
        int left;
    } sparks[3];                // 0x08
    FxCreatureState() {}
    ~FxCreatureState();
};

// The flashes draw() lays over a creature. A member of its own: the clones copy it apart from FxCreatureState
// (the two block copies take different scratch registers).
struct CreatureFlash {          // all of them fade by themselves (everyFrame)
    float burnTime;             // 0x00 (Creature 0x358): seconds it still burns (fxRunCreatureFire)
    float flashRed;             // 0x04 (0x35C): draw() fades the ambient light towards red/blue with these
    float shockTime;            // 0x08 (0x360): seconds sparks still run over it (fxRunCreatureShock)
    float flashBlue;            // 0x0C (0x364)
    float flashGlow;            // 0x10 (0x368): number of halo sprites drawn (x3)
    float charmTime;            // 0x14 (0x36C): seconds it is still charmed (SpellConvertEnemy, SpellConvertUndead): a violet glow
};

class Creature : public GameObject {
public:
    char miniboss;              // 0x4C
    int f50;                    // 0x50
    unsigned char f54;          // 0x54
    signed char f55;            // 0x55: -1 at construction
    float resist[5];            // 0x58: how much of a blow it is spared: fire, cold, poison, disease, magic (displayResistances); 1 all of it, below 0 it hurts more
    float ambientOffset[4];     // 0x6C: added to the ambient light while drawing
    float glowColor[4];         // 0x7C: of the glow round it: red, green, blue and strength, as far as they have come (fxRunCreatureGlow)
    struct Glow {               // 0x8C: copied as one 16-byte block
        short r;                // 0x8C
        short g;                // 0x8E
        short b;                // 0x90
        short a;                // 0x92
        short r2;               // 0x94
        short g2;               // 0x96: set together with g/b (roles not identified yet)
        short b2;               // 0x98
        short pad;
    } glow;
    char glowType;              // 0x9C
    long long flags64;          // 0xA0
    float turnSpeed;            // 0xA8
    signed char species;        // 0xAC: what it is, for the weapons made against a kind: 0x10 undead, 0x12 bugs ("undeadbonus", "bugzapper" in item::create)
    unsigned char fAD;          // 0xAD
    float moveSpeed;            // 0xB0
    Point2 vel;                 // 0xB4
    short turnRate;             // 0xBC
    float damageTaken;          // 0xC0: total damage received
    float pendingDamage;        // 0xC4: of blows below one point, until they make a whole one
    short statA;                // 0xC8: set by setParameters
    short statB;                // 0xCA: at least statA + 1
    short statC;                // 0xCC
#if defined(DEMON_RUN) && !defined(FAYDARK_PC)      // demonrun.cpp: read as a number it is loaded ahead of statA
    int fD0;                    // 0xD0
#else
    GameObject *fD0;            // 0xD0: what comes with its blows. The monsters keep a number here (a pointer, as the clones' copy shows)
#endif
    int fD4;                    // 0xD4
    int fD8;                    // 0xD8

    float statD;                // 0xDC
    float speedScale;           // 0xE0
    float bodyOffset;           // 0xE4: its body is drawn this far ahead of `pos` along its heading
    short statE;                // 0xE8
    bool active;                // 0xEC: within activation range
    bool wasActive;             // 0xF0
    int chunkSet;               // 0xF4
    int createdFrame;           // 0xF8: frameNm when the creature was constructed (Generator)
    int glowFrame;              // 0xFC: frameNm of the last glow trigger (draw compares it with frameNm)
    int f100;                   // 0x100

    Point3 routeTarget;         // 0x104: x and y are -1 when unset
    Point3 wanderTarget;        // 0x110
    short turnVel;              // 0x11C
    AnimationState8 animation;   // 0x120 (~Creature destroys its AnimationState base: flag 0, not a member's 2)
    long long activeChunks;     // 0x228
    float hitPoints;            // 0x230
    float maxHitPoints;         // 0x234
    signed char quiet;          // 0x238: no dust particles when set
    signed char frameSlot;      // 0x239: per-creature frame phase for throttled checks
    char processing;            // 0x23A
    short state;                // 0x23C

    ListHead enemies;           // 0x240
    struct RoutePoint {
        int x, y;
    } route[16];                // 0x244
    int routeIndex;             // 0x2C4
    int routeRetryFrame;        // 0x2C8: persue2 re-plans the route when the frame counter passes it
    int routeCount;             // 0x2CC
    Point3 lastPos;             // 0x2D0: where the creature last made progress (steerAndRouteToPosition)
    int lastMoveFrame;          // 0x2DC: frame of that progress
    bool routeSideFlag;         // 0x2E0: set when the straight path was blocked at the last stuck check
    int stuckCheckFrame;        // 0x2E4: next frame at which being stuck is re-evaluated
    int hurtFlags;              // 0x2E8: kinds of damage received
    short hurtDir;              // 0x2EC: direction the last hit came from
    ListHead hurtBy;            // 0x2F0: the attacker
    float slideSpeed;           // 0x2F4: knockback speed left, decays by 2 per call of slideBack
    Point3 steer;               // 0x2F8: wall/object avoidance vector (zero when none)
    int steerSide;              // 0x304: side the creature is sliding round an obstacle (1 = left, 2 = right, 0 = none)
    Point3 home;                // 0x308
    float homeRadius;           // 0x314
    short charmTimer;           // 0x318
    short stateTimer;           // 0x31A
    short confuseTimer;         // 0x31C
    short startHeading;         // 0x31E: heading at construction
    signed char slowPct;        // 0x320
    int stunEnd;                // 0x324
    int stunStart;              // 0x328
    int lastHurtFrame;          // 0x32C
    Point2 vel2;                // 0x330: velocity (x, y), copied as one 8-byte block
    FxCreatureState fx;         // 0x338: destroyed by ~Creature
    CreatureFlash flash;        // 0x358
    short f370, f372, f374, f376;
    ListHead spells;            // 0x378: ~Creature deletes these objects
    char *showName;             // 0x37C: its name on the screen (tag "ShowName"), 0 when it has none to show
    int timers[16];             // 0x380: status effect timers (frames left, 0 = off); 12 does not count down

    virtual void runSpells(Point3 p);                   // 0x88 (runNewStyleSpells calls it with the middle of the weapon)
    virtual void initMiniboss();                        // 0x90
    virtual const char *getMinibossName();              // 0x98: its name for the boss meter
    virtual int isEnemy(GameObject *other);             // 0xA0: 0 no, 1 or 2 (2: the other is a player-side object)
    virtual void updateEnemy();                         // 0xA8
    virtual int turnToFace(int what, Point3 target);    // 0xB0
    virtual void setState(int state);                   // 0xB8
    virtual void death();                                // 0xC0: called after the load of a dead creature
    virtual void setActiveChunks();                     // 0xC8: called after the load of the common fields

    Creature();
    ~Creature();
    Creature(Point3 pos, short heading, resourceMap *res, float hp, char **tags);
    GameObject *firstEnemy() { return (GameObject *)enemies.first->object; }
    void msg_hurt(float damage, GameObject *from, int kind);
    GameObject *clone();
    int move(Point3 delta);
    int bExitStatePersueIdle();
    void charm(int duration);
    virtual void stun(int duration);            // vtable slot 0xD0
    virtual void confuse(int duration);         // 0xD8
    virtual int getSkillRank(int skill);        // 0xE0
    void root(int duration);
    _modelHeader *getModel();
    int enemyInZone(float radius, short zone);
    int objectInZone(GameObject *o, float radius, short zone);
    int pointInZone(Point3 p, float minR, float maxR, short dir, short zone);
    int turnToFaceEnemy();
    int setStateProcessing(int *state);
    int bFarFromHome();
    Point3 getCurrentRoutePoint();
    void resetRouting();
    void msg_route(int restart);
    void msg_alert(int kind, float radius, Point3 where, GameObject *who);
    void msg_collisionWorld(Point3 where);
    void msg_collision(GameObject *other);
    void msg_moveCollision(GameObject **others);
    void setAnimEventFlags(int anim, float t0, int f0, float t1, int f1, float t2, int f2, float t3, int f3);
    void setAnimEventFlagsResMap(resourceMap *map, int anim, float t0, int f0, float t1, int f1, float t2,
                                 int f2, float t3, int f3);
    int steerAndRouteToPosition(Point3 target);
    int steerAndRouteToEnemy();
    int smartWander();
    Point3 getSmartRandomDestination(int range);
    void persue2(GameObject *target, float unused, float reach, float shootRadius);
    void msg_trigger(int id);
    void addSpell(Spell *spell);
    int objectActivationCheck(int range);
    Spell *checkIfSpellIsRunning(const type_info &t);
    void terminateSpell(const type_info &t);
    void runStandardGlow();
    int creatureAdvanceAnimation(float dt);
    GameObject *ISeeDeadPeople(float radius);
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int who);
    float pathIsClear(Point3 from, short ang, float dist);
    int enemyInZone2(float minR, float maxR, short dir, short zone, float lead, int los);
    int objectIsCrowded(GameObject *o, float zoneRadius, float step, int strict);
    _drawRecord *draw(_modelHeader *model, _texture *texture, _modelHeader *extra);
    void plotRoute(Point3 target, float closeRadius, float shootRadius, int mode);
    int produceMeleeDamage(float reach, int minDamage, int maxDamage, int kind, int flagsArg,
                           item::description *weapon);
    void produceGeneralDamage(float minR, float maxR, short dir, short zone, int minDamage, int maxDamage, int kind,
                             int flagsArg, item::description *weapon);
    GameObject *alternateEnemyInZone(float minR, float maxR, short dir, short zone);
    float pathIsClearForRadius(Point3 from, float lateral, short ang, float radius);
    int steerToPosition(Point3 target);
    int msg_load(char *buf);
    int msg_save(char *buf);
    void slideBack(float dt);
    void newDamageHandler(_modelHeader *model);
    int everyFrame(_modelHeader *model);
    int move2(Point3 delta);
    void flee2(GameObject *from);
    short findClearPath(Point3 from, short ang, char dir, float scale);
    int findEnemyLeadPosition(float speed, Point3 *out);
    short creatureFindLeadYaw(GameObject *target, float speed);
    void finishConstruction();
    void setParameters(float hpScale, float p1, float p2, float p3, float p4, int rollHp);
    int getNextRoutePoint(Point3 *out, Point3 target, float closeRadius, float shootRadius, int mode);
    void creatureSlamEffect(Creature *other, int anim);
    void dropTreasure(Point3 pos, int angle, float p0, float p1, float p2, float p3, float p4, float p5, char *kind);
};

#endif
