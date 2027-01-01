// main/GameObject: the GameObject base (declared in creature.h for now) and the
// small classes of this unit that add no data to it (size 0x4C).
#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "creature.h"
#include "light.h"
#include "bodystruct.h"

extern const char _ctype_[];    // here, ahead of the classes: GCC's CSE hashes the table's name by position (strticmp)

class Blocker : public GameObject {
public:
    Blocker(Point3 pos, short heading, char **tags);
    GameObject *clone();
};

class Player1 : public GameObject {
public:
    GameObject *clone();
    Player1(Point3 pos, short heading, char **tags);
};

class charAmbient_Light : public GameObject {
public:
    GameObject *clone();
    charAmbient_Light(Point3 pos);
};

class charDirectional_Light : public GameObject {
public:
    GameObject *clone();
    charDirectional_Light(Point3 pos);
};

class charDirectional_LightD : public GameObject {
public:
    GameObject *clone();
    charDirectional_LightD(Point3 pos);
};

class PokeReflector : public GameObject {
public:
    PokeReflector(Point3 pos, char **tags);
    GameObject *clone();
    int msg_getPokeName(unsigned short *buf, int who);
    void msg_poke(int who);
};

class WeaponRack : public GameObject {
public:
    int f4C;
    item::description weapon;   // 0x50: the weapon on display
    WeaponRack(Point3 pos, int heading, char **tags);
    GameObject *clone();
    void msg_draw();
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int who);
};

class Counter : public GameObject {
public:
    int count;
    Counter(Point3 pos, char **tags);
    GameObject *clone();
    void msg_trigger(int on);
    int msg_save(char *buf);
    int msg_load(char *buf);
};

class Fire: public GameObject {
public:
    short framesLeft;
    Fire(Point3 pos);
    GameObject *clone();
    void msg_run();
};

class Lever : public GameObject {
public:
    float level;                // 0x4C: how far it is thrown (0..1)
    signed char dir;            // 0x50: 1 swinging up, -1 down
    signed char active;         // 0x51: swinging
    GameObject *clone();
    Lever(Point3 pos, int heading, char **tags);
    void msg_draw();
    void msg_run();
    int msg_load(char *buf);
    int msg_getPokeName(unsigned short *buf, int who);
    void msg_poke(int who);
    int msg_save(char *buf);
};

class WorldPart : public GameObject {
public:
    short door;                 // 0x4C: the door of the map
    short doorHeight;           // 0x4E: its height

    WorldPart(Point3 pos, resourceMap *res, char **tags);
    virtual ~WorldPart();
    GameObject *clone();
};

class Switch : public WorldPart {
public:
    Switch(Point3 pos, char **tags);
    GameObject *clone();
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int who);
};

class ShopDaemon : public GameObject {
public:
    int lastRestock;            // 0x4C: frame of the last restock (every 0x79 frames)
    ShopDaemon(Point3 pos);
    GameObject *clone();
    void msg_run();
};

class Weather : public GameObject {
public:
    int kind;
    int f50;
    float f54;
    unsigned short f58;
    Weather(int kind);
    GameObject *clone();
    void msg_run();
};

class IceChunk : public GameObject {
public:
    short framesLeft;           // 0x4C: a chunk whose count is 0 deletes itself when drawn
    IceChunk(Point3 pos, int heading);
    GameObject *clone();
    void msg_draw();
    void msg_run();
};

class MissileTrap : public GameObject {
public:
    short kind;                 // 0x4C: what it shoots: 0 sparks, 1 an arrow
    short period;               // 0x4E: in frames
    MissileTrap(Point3 pos, int heading, char **tagList);
    GameObject *clone();
    void msg_run();
    void msg_trigger(int on);
};

class Candle2 : public GameObject {
public:
    signed char listed;         // 0x4C: in the run list
    char drawn;                 // 0x4D
    Candle2(Point3 pos);
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class TestLocation : public GameObject {
public:
    int index;                  // 0x4C
    TestLocation(Point3 pos, short heading, char **tags);
};

class Vehicle;

class VehicleBodySphere : public GameObject {
public:
    Vehicle *vehicle;           // 0x4C
    float along;                // 0x50: its place along the vehicle
    VehicleBodySphere(Vehicle *vehicle, float f, float r);
    GameObject *clone();
    void msg_collision(GameObject *other);
};

class WaterSpout : public GameObject {
public:
    Point3 jet;                 // which way the water goes, 18.4 long
    signed char listed;         // 0x58: in the run list
    char drawn;                 // 0x59
    WaterSpout(Point3 pos, int h);
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class GlowingShaft : public GameObject {
public:
    int framesLeft;
    int life;                   // frames it lasts
    short red;
    short green;
    short blue;
    GlowingShaft(Point3 pos, int life, int a, int b, int c);
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class LooseFire : public GameObject {
public:
    ListHead owner;             // who lit it, linked
    int endFrame;               // 0x50: the frame after which it goes out
    LooseFire(Point3 pos, GameObject *owner);
    GameObject *clone();
    void msg_run();
    void msg_collision(GameObject *other);
};

// A shard of ice thrown by the Frost Storm: it flies on with `vel` and is gone 120 frames after its creation.
class FrostStormIceShard : public GameObject {
public:
    int landed;
    float scale;                // 0x50
    Point3 vel;                 // 0x54
    int expireFrame;            // 0x60
    FrostStormIceShard(Point3 at, Point3 vel, float scale);
    void msg_run();
    void msg_draw();
};

#include "projectile.h"

class JumpGate : public GameObject {
public:
    signed char f4C;
    signed char f4D;
    signed char f4E;
    signed char f4F;
    unsigned char f50[64];
    unsigned char f90[64];
    signed char fD0;
    float fD4;
    AnimationState anim;   // 0xD8
    Light light;           // 0x100
    struct {
        float v[8];
    } f13C;
    _modelHeader *model;        // 0x15C
    _texture *texture;          // 0x160
    JumpGate(Point3 pos, short heading, char **tags);
    GameObject *clone();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_poke(int who);
    void msg_draw();
    int msg_getPokeName(unsigned short *out, int who);
    void msg_run();
    ~JumpGate();
};

class LightEffect : public GameObject {
public:
    LightEffect(Point3 pos, float a, float b, float c, float d, float e, float f, float g, float h, float i,
                float j, float k, float l, GameObject *owner = 0, int flag = 0);

    Light light;           // 0x4C
    ListHead follows;           // the object it stays above, linked
    float red, green, blue, strength, redStep, greenStep, blueStep, strengthStep, reach, reachStep;
    int endFrame;
    int darkens;                // set: the colours may go below 0, it takes light away
    GameObject *clone();
    void msg_run();
};

class PushPhysicsProp : public GameObject {
public:
    float floorHeight;          // of the ground under it
    _body body;                 // 0x50
    Point3 supportPos;          // what it stands on: its own place, or that of the block below; a corner too far from it tips it over
    int fF4;
    int tipTime;                // frames it still tips
    int pushTime;               // 0xFC: counts down after a push
    float halfSize;             // half an edge of the block
    _modelHeader *model;
    _texture *texture;
    char *lumpName;             // 0x10C: the lump's name, then the model's and the texture's
    char *modelName;
    char *textureName;
    GameObject *clone();
    PushPhysicsProp(Point3);
    PushPhysicsProp(Point3 at, short h, char *lump, char *model, char *tex, float strength);
    void msg_draw();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_collision(GameObject *other);
    void msg_run();
};

class WebTrap : public GameObject {
public:
#if defined(WEBTRAP_RUN) || defined(FAYDARK_PC)     // webtraprun.cpp: as a pointer it changes the order of the loads
    int f4C;                    // 0x4C: it has caught someone
#else
    GameObject *f4C;            // 0x4C: the clone's copy only matches with a pointer
#endif
    int f50;
    Point3 f54;
    Point3 f60;
    Point3 f6C;
    Point3 f78;
    signed char f84;            // counts down when it is over
#if defined(WEBTRAP_CTOR) && !defined(FAYDARK_PC)      // webtrapctor.cpp: the constructors clear it themselves, later than a ListHead's own would
    ListNode *f88;
#else
    ListHead f88;               // 0x88: whom it holds
#endif
    _texture *f8C;              // 0x8C: spiderweb.tex
    int f90;
    int f94;
    int f98;
    float f9C;
    WebTrap(Point3 a, Point3 b);
    void msg_draw();        // first: the key function
    void msg_run();
    WebTrap(Point3 at, short h, char **tags);
    GameObject *clone();
};

class AnimatedMissile : public Projectile {
public:
    char hitsObjects;           // set: what it meets ends it too, not only the ground
    int endFrame;
    int voice;                  // the sound of its flight
    Point3 velocity;
    _vagHeader *hitSound;
    AnimationState anim;   // 0x70
    GameObject *clone();
    virtual int getCollisionEffect();    // 0x88: the effect shown on impact
    void draw(_modelHeader *model, _texture *texture, float scale);
    void msg_collision(GameObject *other);
    void msg_run();
    AnimatedMissile(resourceMap *res, Point3 at, Point3 dir, int h, Creature *owner, _vagHeader *shot, _vagHeader *hit);
    void msg_draw();
};

class GlowingCylinder : public GameObject {
public:
    int framesLeft;
    short red;
    short green;
    short blue;
    int trail1;                 // the two trails that circle round it (P_StartTrail)
    int trail2;
    GlowingCylinder(Point3 pos, int a, int b, int c, int d);
    GameObject *clone();
    void msg_draw();
    void msg_run();
};

class FireBomb : public GameObject {
public:
    unsigned char f4C;
    unsigned char scorchCount;  // marks its bomblets left on the floor
    signed char skyDrop;
    signed char fireOK;
    int period;                 // frames between two drops
    int timer;
    GameObject *clone();
    FireBomb(Point3 pos, short heading, char **tags);
    void msg_run();
};

class dustCloud : public GameObject {
public:
    Point3 startPos;
    int endFrame;
    int strength;               // how far the cloud grows; a tenth of it is the particles a frame
    float cloudRadius;
    int hurtsCyclops;           // 0: a Cyclops is spared
    int damage;
    dustCloud(Point3 pos, int delay, int rate, int a, int b);
    GameObject *clone();
    void msg_run();
};

class FireBomblet;
class FireBombletJr : public GameObject {
public:
    Point3 velocity;
    unsigned char bounces;
    signed char leavesFire;
    unsigned short tumble;      // angle
    unsigned short tumbleSpeed;
    float lowestZ;              // it dies below this
    long long parts;            // a bit per drawn part of the model
    GameObject *clone();
    void msg_draw();
    void bounce();
    FireBombletJr(FireBomblet *parent);
    void msg_run();
};

class FireTrail : public GameObject {
public:
    Point3 otherEnd;            // it burns between pos and this
    int endFrame;
    unsigned char kind;         // not 0: trackfireTrailParticle
    ListHead owner;
    FireTrail(Point3 pos, Point3 dir, int kind, GameObject *owner, float seconds);
    GameObject *clone();
    void msg_collision(GameObject *other);
    void msg_run();
};

class FireTrailMaker : public GameObject {
public:
    int f4C;
    int f50;
    int f54;
    ListHead f58;
    ListHead f5C;
    short f60;
    short f62;
    unsigned short f64;
    short f66;
    float f68;
    ListHead f6C;
    FireTrailMaker(Point3 pos, short h, GameObject *a, GameObject *b, float secs, float p2, float p3, short s1, short s2,
                   float p4);
    GameObject *clone();
    void msg_run();
};

struct WaveEntry {
    float f00[9];               // how a wave is turned: its side, its front and up
};

struct Line;                    // line.h

class WaveMaker : public GameObject {
public:
    WaveEntry waves[50];   // 0x4C
    unsigned short f754;
    unsigned short f756;
    int age;                    // frames since it began
    int f75C;
    float waterHeight;
    Line *line;                 // the line the waves travel along; its point count is the number of wavelets in the cycle
    WaveMaker(Point3 at, short h, char **tags);
    GameObject *clone();
    void getWaveletMat(int index, float t, Matrix33 *out);
    void doWaveletReflection(Point3 *at);
    void doWaveletCollision(Point3 *at, int type);
    void doWavelet(Point3 *at, Matrix33 *m, int phase);
    void msg_run();
};

class FlyingText : public GameObject {
public:
    unsigned char text[10];     // 0x4C
    unsigned short wtext[16];   // 0x56
    int offsetX;                // where it stands on the screen, off the place it belongs to
    int offsetY;
    int f80;
    int f84;
    int hidden;
    int f8C;
    int wide;                   // the text is in `wtext`
    short alpha;                // 0x94: how visible the text is
    short framesLeft;           // 0x96: frames left
    FlyingText(Point3 pos, char *str, int a, int b, int c, int d, unsigned short *wstr);
    GameObject *clone();
    void msg_draw();
    void msg_run();
};

class FireEffect : public GameObject {
public:
    ListHead f4C;
    int framesLeft;             // 0 for no limit
    short size;
    char picture;               // 0 to 59: "fire%d.tex"
    FireEffect(Point3 pos, float seconds);
    GameObject *clone();
    void msg_run();
    void msg_draw();
    void msg_collision(GameObject *other);
};

class FrostStormSpell : public GameObject {
public:
    int f4C;
    int f50;
    float f54;
    float f58;
    int f5C;
    Point3 f60;
    ListHead f6C;
    Light light;           // 0x70
    FrostStormSpell(Point3 pos, int delay, float scale, int count, GameObject *owner, Point3 dir);
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class Sparks : public Projectile {
public:
    int endFrame;               // 0 once it has hit
    Point3 velocity;
    Light light;           // 0x64
    _vagHeader *hitSound;
    int voice;
    int damageMax;
    int damageMin;
    int burstDamage;            // 0: no explosion at the end
    int burstReach;
    Sparks(Point3 pos, Point3 dir, Creature *owner, _vagHeader *v1, _vagHeader *v2, int a, int b, int c, int d);
    GameObject *clone();
    void msg_draw();
    void msg_collision(GameObject *other);
    void msg_run();
};

class OniBall : public Projectile {
public:
    int endFrame;
    int f58;
    Point3 velocity;
    Point3 target;              // where it flies to
    signed char givesMana;     // else hit points
    Light light;           // 0x78
    int fB4;
    OniBall(Point3 pos, int, GameObject *owner, _vagHeader *);
    GameObject *clone();
    void msg_run();
    void msg_draw();
    void msg_collision(GameObject *other);
};

class LostSoul : public Projectile {
public:
    int endFrame;
    Point3 velocity;
    Light light;           // 0x64
    int fA0;
    int straight;               // it keeps its way; else it turns round and round
    int lit;                    // its light follows it
    int trail;
    LostSoul(Point3 pos, Point3 dir, int h, _vagHeader *v, int a, int b);
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class UnholyAura : public GameObject {
public:
    int startFrame;
    int endFrame;
    int fading;                 // 1 once its owner is gone, else -1
    float glow;                 // part of the alpha of its rings
    Light light;           // 0x5C
    ListHead owner;
    int f9C;
    UnholyAura(Point3 pos, GameObject *owner, float seconds, _vagHeader *sound);
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class IceBall : public Projectile {
public:
    int endFrame;               // 0 once it has hit
    Point3 velocity;
    Light light;           // 0x64
    _vagHeader *hitSound;
    int voice;
    int damage;
    IceBall(Point3 pos, Point3 dir, Creature *owner, _vagHeader *v1, _vagHeader *v2, int n);
    GameObject *clone();
    void msg_draw();
    void msg_run();
};

class Skill;
class GroundPoundEffect : public GameObject {
public:
    signed char frame;          // 0x4C: how many it has lived
    signed char rank;           // 0x4D: of the skill
    signed char f4E;
    signed char inWater;        // 0x4F
    signed char small;          // 0x50: it was made in the air, away from the ground: no dust, debris or shake
    float glowRadius;           // 0x54: of the light, shrinking
    Skill *skill;               // 0x58
    Light light;           // 0x5C
    ListHead source;            // 0x98: the caster
    GameObject *clone();
    void msg_run();
    GroundPoundEffect(Point3 at, short h, Skill *skill, int n, Creature *caster);
};

class DoorSwing : public WorldPart {
public:
    unsigned short angle;
    float speed;
    signed char side;           // 1 or -1: away from who opened it
    DoorSwing(Point3 pos, char **tags);
    GameObject *clone();
    int msg_load(char *buf);
    void msg_run();
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int who);
    int msg_save(char *buf);
    void msg_trigger(int id);
    virtual void msg_presave();         // 0x88
};

class RollDoor : public WorldPart {
public:
    float speed;
    int openFrames;             // how long it has been opening
    short roll;                 // angle
    short opening;
    RollDoor(Point3 pos, short heading, char **tags);
    GameObject *clone();
    void msg_draw();
    void msg_run();
    int msg_load(char *buf);
    void msg_poke(int who);
    int msg_save(char *buf);
    int msg_getPokeName(unsigned short *buf, int who);
    void msg_trigger(int id);
    virtual void msg_presave();         // 0x88
};

class FloorSwitch : public WorldPart {
public:
    unsigned char isPressed;
    float sunk;                 // how far it is down, 0 to 1
    FloorSwitch(Point3 pos, char **tags);
    GameObject *clone();
    void msg_run();
    int msg_save(char *buf);
    int msg_load(char *buf);
};

class Ice : public GameObject {
public:
    char *lumpName;             // the lump of its model and texture
    char *modelName;            // the model's name
    char *textureName;          // the texture's name
    char *f58;
    char *f5C;
    _modelHeader *model;        // 0x60
    _texture *texture;          // 0x64
    Ice(Point3 pos, short heading, char *lump, char *model, char *texture, char *a, char *b);
    GameObject *clone();
    void msg_draw();
    void msg_run();
};

class CosmeticProp : public GameObject {
public:
    char *lumpName;             // lump name
    char *modelName;            // first resource name
    char *textureName;          // second resource name
    _modelHeader *model;
    _texture *texture;
    GameObject *clone();
    CosmeticProp(Point3 at, short heading);
    CosmeticProp(Point3 at, short heading, int addFlags, int h, int r, char *lump, char *res, char *res2);
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_draw();
};

class CosmeticPropAnim : public GameObject {
public:
    char *lumpName;             // lump name
    char *modelName;            // resource names
    char *textureName;
    char *animName;             // animation name
    _modelHeader *model;
    _texture *texture;
    AnimationState anim;   // 0x64
    char f8C;
    int parts;                  // the parts of the model that are drawn
    int animFlags;              // bit 0 start at the end of the animation, bit 1 play it as a loop (mode 4)
    GameObject *clone();
    CosmeticPropAnim(Point3 at, short heading);
    CosmeticPropAnim(Point3 at, short heading, int addFlags, int h, int r, char *lump, char *res, char *res2,
                     char *animName, int loopFlags, int parts);
    void msg_run();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_draw();
};

class RecallEffect : public GameObject {
public:
    int f4C;
    int f50;
    unsigned char f54;
    unsigned char f55;
    float f58;
    float f5C;
    RecallEffect(Point3 at);
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class Shooter : public GameObject {
public:
    char playerNear;            // a player is within 720 units: it runs every frame
    char arrowsLeft[4];         // for each of the four directions: frames it goes on shooting, an arrow every 8
    short kind;                 // what it shoots: 0 sparks, 1 arrows
    short period;               // in frames
    Shooter(Point3 pos, int heading, char **tagList);
    GameObject *clone();
    void msg_run();
    int msg_save(char *buf);
    int msg_load(char *buf);
};

class DoorSecret : public WorldPart {
public:
    unsigned short moveX;       // quarter units it has moved along x
    short moveY;                // and along y
    int openFrame;
    unsigned char open;
    DoorSecret(Point3 pos, char **tags);
    GameObject *clone();
    int msg_load(char *buf);
    void msg_poke(int who);
    int msg_save(char *buf);
    int msg_getPokeName(unsigned short *buf, int who);
    void msg_run();
    void msg_trigger(int id);
};

class PointSourceSound : public GameObject {
public:
    AnimationHeader *sequence;  // this or `vag`
    void *vag;
    int f54;
    int range;
    float volume;
    int voice;                  // 0x60: the sound's id, -1 while none plays
    signed char inRange;
    PointSourceSound(Point3 pos, AnimationHeader *anim, void *data, int a, int b, float c);
    ~PointSourceSound();
    void msg_run();
    GameObject *clone();
};

class poisonGasSpell : public GameObject {
public:
    ListHead owner;             // who cast it, linked
    Point3 startPos;
    int endFrame;
    int strength;               // how far the cloud grows; a tenth of it is the particles a frame
    float cloudRadius;
    int f68;
    int poison;                 // what it does (attribute 0x17)
    poisonGasSpell(Point3 pos, int delay, int a, int b, GameObject *owner, int c);
    GameObject *clone();        // first: the key function (gameobject.cpp emits the vtable, _$_ and __tf)
    void msg_run();
    void msg_draw();
};

class UserParamProp : public GameObject {
public:
    _modelHeader *model;
    _texture *texture;
    AnimationState8 anim;  // 0x54
    int active;                 // near enough to run
    long long parts;            // the parts of the model that are drawn (its tag "animMask")
    int pokeFrame;              // frameNm when it was poked
    GameObject *clone();
    UserParamProp(Point3, short, char **);
    void msg_run();
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int who);
    void msg_draw();
};

class Container : public GameObject {
public:
    char *lumpName;             // the lump, then the names of the resources it holds
    char *modelName;
    char *textureName;
    char *brokenModel;          // the names of its pieces
    char *brokenTexture;
    _modelHeader *model;        // 0x60: its model
    _texture *texture;          // 0x64: and the model's texture
    int contents;               // 0x68: 1 breaks when hurt, 4 a powder barrel that can be lit, 8 cannot be pushed, 0x200 all its pieces fly
    Point2 pushVel;             // how it slides on after a push
    int fuseLeft;               // frames until a powder barrel explodes
    int fuseSound;
    char inWater;               // 0x7C: it stands in water
    int state;                  // 0 whole, 1 goes to pieces, 2 its fuse burns, 3 it was lit
    Container(Point3 pos, short heading, char **tags);
    Container(Point3 pos, short heading, char *lump, char *name0, char *name1, char *name2, char *name3, int radius, int height,
              int contents, char **tags);
    GameObject *clone();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_draw();
    void msg_poke(int who);
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_collision(GameObject *other);
    void msg_run();
    int msg_getPokeName(unsigned short *buf, int who);
};

class Prop : public GameObject {
public:
    _modelHeader *model;
    _texture *texture;
    char lumpName[16];          // empty when the model was given
    char modelName[64];
    char textureName[64];
    long long parts;            // the parts of the model that are drawn, a bit for each
    Point3 center;              // of the model's box: it turns about it
    Point2 speed;               // across, in units a second
    int pokeFrame;              // frameNm when it was poked: it is lit for three frames
    float centerHeight;         // of `center` above the bottom of the box
    short spin;                 // added to the heading each frame
    short restTime;             // frames until it may come to rest; below -60 it sinks into the ground (msg_run)
    Matrix34 matrix;
    short propFlags;            // 1 at rest, 2 keeps running, 8 sounds of wood, 0x10 of metal, 0x20 its spin is limited
    GameObject *clone();
    Prop();                // not defined; the subclasses' implicit constructors need one
    Prop(Point3 pos, int c);
    Prop(Point3, short, char **);
    Prop(Point3, _modelHeader *, _texture *, long, int, Matrix34 *);
    Prop(Point3, char *, char *, char *, long, int, Matrix34 *);
    Prop(Point3, char *, char *, char *, long, int);
    Prop(Point3, _modelHeader *, _texture *, long, int);
    void init(int c);
    void msg_draw();
    void msg_run();
    int msg_save(char *buf);
    int msg_load(char *buf);
};

class ParticleProp : public Prop {
public:
    ParticleProp(Point3 pos, int c);
    GameObject *clone();
    void msg_run();
};

struct PropBlock {
    long long q[9];
};

class NPC : public Creature {   // only what objectFindAnimation uses
public:
    char lumpName[0x20];        // 0x3C0
    char modelName[0x20];       // 0x3E0
    char textureName[0x20];     // 0x400
    _modelHeader *model;        // 0x420
    _texture *texture;          // 0x424
    short f428;
    short f42A;
    char f42C[0x40];
    Vehicle *vehicle;           // 0x46C: the one it drives (Vehicle::AddNPCDriver)
    bool f470;                  // 0x470
    NPC(Point3 pos, short heading, char *name, char *model, char *tex, char *idle, int v, float speed, char **tags);
    GameObject *clone();        // first: the key function (gameobject.cpp emits the vtable, _$_ and __tf)
    int msg_load(char *buf);
    int msg_save(char *buf);
    void setState(int s);
    void msg_trigger(int id);
    NPC(Point3 pos, short heading, char **tags);
    void msg_run();
    void msg_draw();
    static void specificSetup();
    void msg_hurt(float damage, GameObject *from, int kind);
    _modelHeader *getModel();
};

class Rondo : public Creature {
public:
    ListHead f3C0;              // 0x3C0
    int f3C4;                   // 0x3C4: set once the trigger has fired
    Rondo(Point3 pos, short heading, char **tags);
    void setState(int s);
    void msg_trigger(int id);
    void msg_draw();
    void msg_run();
};

class ParticleMorphEffect : public GameObject {
public:
    int f4C;                // frame the effect ends on
    int f50;                // frame it started on
    Creature *f54;          // the creature that turns into
    Creature *f58;          // the one it turns from
    ParticleMorphEffect(Creature *from, Creature *to);
    void msg_run();
};

class PhProp : public Prop {
public:
    item::description contents;     // 0x148
    _body body;                 // 0x190
    float floorHeight;          // of the ground under it
    int lastPart;               // 0x22C: the number of the last part that is drawn, -1 for none
    int touching;               // a corner of it hit the ground in this frame
    int f234;
    char glows;                     // 0x238: draws the item halo
    char inWater;
    char burning;               // 1 it burns as it flies, 2 it has set the ground on fire
    float bounce;               // 0x23C: -0.1 or -0.4 (initStuff)
    float scale;                    // 0x240
    GameObject *clone();
    void msg_run();
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int who);
    void msg_draw();
    void setOnFire(int on);
    void initStuff(int c);
    PhProp();               // not defined; the subclasses' implicit constructors need one
    PhProp(Point3 at, Matrix34 *mat, char *lump, char *model, char *texture, long drawFlags, int c, item::description *d,
           float sc);
    PhProp(Point3 at, char *lump, char *model, char *texture, long drawFlags, int c, item::description *d, float sc);
    PhProp(Point3 at, _modelHeader *model, _texture *texture, long drawFlags, int c, item::description *d, float sc);
    PhProp(Point3 at, short h, _modelHeader *model, AnimationState *anim, char *lump, char *name, char *texture, long drawFlags,
           int c, item::description *d, float sc);
};

class GutChunk : public PhProp {
public:
    GutChunk(Point3 pos, int kind, int count, float scale);
    GutChunk(Point3 at, char *lump, char *model, char *texture, long drawFlags, int c, int kind, float scale);
    GutChunk(Point3 at, short h, _modelHeader *model, AnimationState *anim, char *lump, char *name, char *texture,
             long drawFlags, int c, int kind, float scale);
    int kind;                   // 1 not drawn, 2 ecto and 4 slime for blood, 8 leaves no splats
    float lastVelZ;             // body.vel.z of the last frame: when it turns the chunk has hit the ground
    Point3 startPos;
    int splatsLeft;
    char settled;               // the splat where it comes to rest has been made
    GameObject *clone();
    void msg_run();
    void msg_draw();
};

class LooseIceChunk : public PhProp {
public:
    LooseIceChunk(Point3 pos, int drawFlags);
    GameObject *clone();
};

class FrostStormIceChunk : public PhProp {
public:
    FrostStormIceChunk(Point3 pos, int drawFlags);
    GameObject *clone();
};

class PhIce : public PhProp {
public:
    int age;                    // frames; it leaves a trail for the first 90
    int hits;                   // how often it has hit the ground, up to 3
    PhIce(Point3 pos, char *lump, char *model, char *texture, long drawFlags, int c);
    GameObject *clone();
    void msg_run();
};

class ItemProp : public Prop {
public:
    item::description contents;     // 0x148
    GameObject *clone();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int who);
    void msg_draw();
    ItemProp(Point3, item::description *, int);
    ItemProp(Point3, item::description *, Matrix34 *);
    ItemProp(Point3, short, char **);
};

class Torch : public GameObject {
public:
    Light light;           // 0x4C
    signed char f88;
    unsigned char f89;
    char f8A;                   // 0x8A: how it burns, 0 when it is out
    GameObject *clone();
    int msg_load(char *buf);
    void msg_draw();
    Torch(Point3 pos, char **tags, int lit);
    void msg_collision(GameObject *other);
    void msg_run();
    int msg_save(char *buf);
};

class Lamp : public GameObject {
public:
    Light light;           // 0x4C
    char f88;
    unsigned char f89;
    GameObject *clone();
    void msg_draw();
    Lamp(Point3 pos);
    void msg_run();
};

class FireBomblet : public GameObject {
public:
    Point3 velocity;
    Light light;           // 0x58
    int voice;                  // the sound that plays, -1 for none
    signed char falling;        // it has begun to come down
    signed char flashed;        // its light flared up at the first hit and fades
    signed char bounces;
    signed char thrown;         // it was given a velocity
    signed char hold;           // setHold: it lies in the catapult
    signed char leavesFire;
    float floorZ;               // where it bounced last
    float lowestZ;              // it dies below this
    unsigned short tumble;      // angle
    unsigned short tumbleSpeed;
    char *scorchCount;          // its thrower's count of scorch marks, 0 after detach
    long long parts;            // a bit per drawn part of the model
    FireBomblet(Point3 target, short heading, char *owner, Point3 pos, Point3 *vel, int n);
    void bounce();
    ~FireBomblet();        // first: the key function
    void msg_run();
    void setHold(int v);
    void detach();
    GameObject *clone();
    void msg_draw();
};

// One puff of the smoke of a fire; the numbers are sixteenths of a unit from the fire.
struct Smokelet {
    short x, y;
    short age;                  // its height, and with that how old it is
    short dx, dy;               // what is added each frame
};

class StaticFire : public GameObject {
public:
    float f4C;
    float f50;
    float f54;
    float f58;
    float f5C;
    float f60;
    float f64;
    float f68;
    char f6C;
    char f6D;
    char f6E;
    char f6F;
    char f70;
    unsigned short f72;
    unsigned short f74;
    short f76;
    short f78;
    short f7A;
    int f7C;
    Light light;           // 0x80
    char text[1000];       // 0xBC
    Smokelet *smokelets;        // 0x4A4: a ring of f76, from f7A to f78
    StaticFire(Point3 at, float life, int n, float scale);
    ~StaticFire();
    void init();
    void newWind(int angle);
    void addSmokelet();
    StaticFire(Point3 at, short h, char **tags);
    void msg_draw();
    GameObject *clone();
    void updateSmokelets();
    void msg_run();
};

class Root: public Projectile {
public:
    int startFrame;
    int endFrame;
    Point3 f5C;
    Light light;           // 0x68
    Point3 fA4;
    GameObject *target;
    int fB4;
    int trail;
    int fBC;
    Root(Point3 at, int unused, Creature *owner, float secs, _vagHeader *snd);
    GameObject *clone();        // first: the key function
    void msg_run();
    void msg_draw();
};

class HolyBolt : public Projectile {
public:
    int endFrame;               // 0x54: when its time is up; 0 once it has hit
    Point3 vel;                 // 0x58
    GameObject *target;         // 0x64: the undead it homes on
    Point3 goal;                // 0x68: where it flies to
    Light light;           // 0x74
    int sound;                  // 0xB0 (msg_run pans it; nothing sets it)
    int trail;                  // 0xB4
    Skill *skill;               // 0xB8
    int rank;                   // 0xBC
    GameObject *clone();
    void msg_collision(GameObject *other);
    void msg_run();
    void msg_draw();
    HolyBolt(Point3 at, int heading, int rank, Creature *owner, Skill *skill);
};

class Lantern : public GameObject {
public:
    Light light;           // 0x4C
    Point3 f88;
    char f94;
    char f95;                   // 0x95: frames counted in msg_run
    Lantern(Point3 pos);
    GameObject *clone();
    void msg_draw();
    void msg_run();
};

class DummyDamager : public Projectile {
public:
    Point3 velocity;
    int damagerFlags;           // 1 ends at whatever it hits, 2 at the ground, 4 meets objects, 8 sets fire, 0x10 frost
    int hurtKinds;
    float damage;
    short framesLeft;
    unsigned short f6E;
    int f70;
    DummyDamager(Point3 pos, Point3 vel, int a, int radius, int flags, float f, int c, Creature *owner, short s);
    GameObject *clone();
    void msg_run();
    void msg_collision(GameObject *other);
    void msg_draw();
};

class FallPlatform : public WorldPart {
public:
    GameObject *state;          // 0x50: (its copy in clone() needs the pointer type) saved with the platform as an int state,
                                // 0 until triggered
    int timer;
    float fallSpeed;
    float fallen;               // how far
    int visitFrame;             // the frame findPath came by in
    int pathFrame;              // the frame it was on a path in
    char pathEnd;               // 0x68: the path of platforms ends here
    char startsPath;            // 0x69: stepping on it looks for a path
    short pathDepth;            // 0x6A: how far along the path it is
    short shakeCut;             // frames less it shakes before it falls
    FallPlatform(Point3 pos, char **tags, int variant);
    GameObject *clone();
    void msg_trigger(int id);
    int findPath(int depth);
    void msg_run();
    int msg_save(char *buf);
    int msg_load(char *buf);
};

class Candle : public GameObject {
public:
    Light light;           // 0x4C
    int f88;
    signed char listed;         // 0x8C: in the run list
    char drawn;                 // 0x8D
    int f90;
    GameObject *clone();
    Candle(Point3 pos, int kind);
    void msg_run();
    void msg_draw();
};

struct ShockChainLink {
    ShockChainLink *next;       // 0x0
    void *pad04[2];
    GameObject *target;         // 0xC
};

class ShockProjectile : public GameObject {
public:
    Skill *skill;               // 0x4C
    ListHead list50;
    ListHead list54;            // 0x54: the objects this bolt already jumped to (ShockChainLink *)
    int endFrame;               // 0x58: the frame it fades out by
    char pad5C[0x120 - 0x5C];
    Point3 dir;                 // 0x120: heading unit vector, scaled by the range
    int lightning[8];           // 0x12C: the lightning bolts between the objects of the chain (-1 = not yet)
    Light light;                // 0x14C
    char rank;                  // 0x188
    char depth0;                // 0x189 (cleared with the depth below)
    char maxDepth;              // 0x18A
    char depth;                 // 0x18B
    float rangeSq;              // 0x18C
    float range;                // 0x190: how far the direction vector reaches
    ListHead list194;
    GameObject *clone();
    void msg_draw();
    int alreadyChained(GameObject *obj);
    ~ShockProjectile();
    ShockProjectile(Point3 at, short heading, GameObject *caster, Skill *skill, int rank);
    void buildShockChainList(Point3 *from);
    void msg_run();
};

class Savepoint : public GameObject {
public:
    AnimationState anim;   // 0x4C
    long long parts;            // a bit per drawn part of the model
    int litFrames;              // 0 while it is dark
    int saving;
    Light light;           // 0x88
    char active;                // 0xC4: near enough to run
    char saved;                 // 0xC5: it has saved, and throws up particles
    char playersLeft;           // 0xC6: the players were away since it saved last
    char nmReady;               // 0xC7: how many stand on it, -1 when some may not
    char nmNear;                // 0xC8: how many stand on it
    char localNear;             // 0xC9: one of them is a player here
    int burstFrame;             // 1 to 3 while a ring of sparks flies from it
    Savepoint(Point3 pos, short heading, char **tags);
    GameObject *clone();
    int msg_load(char *buf);
    void msg_poke(int who);
    void msg_draw();
    void saveActivate();    // defined in stubs5.cpp
    void updatePlayersReady();
    void msg_run();
    int msg_save(char *buf);
    int msg_getPokeName(unsigned short *buf, int who);
};

class Chest : public GameObject {
public:
    short gold;
    int openFrame;              // the frame it was poked in; one with a bomb blows up 90 frames later
    int parts;                  // a bit per drawn part of the model; 1 once the gold is taken
    signed char bomb;           // it blows up when it is opened
    signed char look;           // which entry of chestResourceList
    AnimationState anim;   // 0x5C
    int opened;                 // 0 closed, 1 opening, 2 open
    Chest(Point3 pos, short heading, char **tags, int type);
    GameObject *clone();
    int msg_load(char *buf);
    void msg_draw();
    int msg_getPokeName(unsigned short *buf, int who);
    void msg_run();
    void msg_poke(int who);
    int msg_save(char *buf);
};

// A pile of gold on the floor (size 0xC0).
class Gold : public GameObject {
public:
    Gold(Point3 pos, int amount);
    Gold(Point3 at, char **tags);

    char landed;                // 0x4C: its drop animation is over
    int createdFrame;           // 0x50: frameNm when it was created
    int f54;
    AnimationState anim;   // 0x58
    int amount;            // 0x80
    Point3 sparks[5];           // where the five sparks stand (msg_draw)
    GameObject *clone();
    void msg_run();
    void msg_draw();
    void msg_collision(GameObject *other);
    int msg_save(char *buf);
    int msg_load(char *buf);
};

// A thrown weapon (size 0x1B0 or more); only the members its destructor tears down are known.
class MissileWeapon : public Projectile {
public:
    struct Hit {
        int f00;
        int f04;
        ListHead list;          // 0x08
        Point3 pos;             // 0x0C
    };
    struct HitSet {
        Hit hits[5];
    } hitSet;                   // 0x54
    signed char result;         // what became of it: 0 it flies, 1 it hurt a monster, 2 it was stopped, 3 it hurt a player
    signed char active;         // near enough to run
    int kind, damageMin, damageMax, fDC, fE0, skill, hurtKinds, endFrame, voice, shadowBall;
    signed char firstDraw;      // the first weapon effect runs once with other parameters
    short spinSpeed;            // 0 for none
    short spinAngle;            // spin angle
    signed char spinAxis;       // spin axis
    struct Matrix {             // 3 x 3
        float m[3][3];
    } stuckTurn;
    ListHead stuckIn;           // the creature it sticks in
    item::description *weapon;  // 0x128: what it was shot with: its magic
    struct Block64 {
        int w[16];
    } weaponState;
    int trail;                  // 0x16C: particle trail id, 0 = none
    Light light;                // 0x170
    Point3 velocity;            // in units a second
    _vagHeader *hitSound;       // 0x1B8: the sound of a hit
    _modelHeader *model;
    _texture *texture;
    GameObject *clone();
    MissileWeapon();        // not defined; the subclasses' implicit constructors need one
    MissileWeapon(int kind, _modelHeader *model, _texture *tex, Point3 at, Point3 dir, int h, Creature *owner,
                  _vagHeader *shot, _vagHeader *hit, int a, int b, int c, int d, int e, int f,
                  item::description *desc);
    ~MissileWeapon();
    virtual int findClosestShadowBall(GameObject *target);  // 0x88
    void msg_draw();
    void msg_run();
    void msg_collision(GameObject *other);
};

class playerProjectile : public MissileWeapon {
public:
    ListHead f1C4;
    short f1C8;                 // compared with a sign there
    signed char f1CA;
    playerProjectile(_modelHeader *model, _texture *tex, Point3 at, Point3 dir, int h, Creature *owner, _vagHeader *shot,
                     _vagHeader *hit, int a, int b, int c, int d, int e, char f, item::description *desc);
    GameObject *clone();
    void msg_draw();
    void msg_run();
};

class beetleProjectile : public MissileWeapon {
public:
    ListHead f1C4;
    AnimationHeader *f1C8;
    beetleProjectile(Point3 at, Point3 dir, int h, Creature *owner, int a, int b, int c, int d, int e, AnimationHeader *hdr);
    GameObject *clone();
    void msg_collision(GameObject *other);
    void msg_run();
    void msg_draw();
};

// Spatial grids and name hashes of the object system.
extern ListHead objectGrid[120][120];
extern ListHead ghostObjectGrid[120][120];
extern GameObject *objectHash[512];
extern char *stringHash[512];
extern ListHead offTheGrid_00486890;
extern int objectStrings;

void runObjectsTask();
void drawObjectsTask();
void engineAddTask(void (*task)(), int priority, char *name, int flags);

void objectInit();
void objectRemoveString(char *name, GameObject *obj);

#endif
