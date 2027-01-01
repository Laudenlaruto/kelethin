// Creature: the base class of monsters and players (GameObject -> Creature).
// Original translation unit: main/Creature (0x00108528-0x00113CE0).
//
// Only the parts of the layout the decompiled functions touch are named; the
// rest is padding. GCC 2 puts the vptr at the point of the first virtual
// declaration, which is why it shows up at 0x48 below.
#ifndef CREATURE_H
#define CREATURE_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "item.h"
#include "list.h"
#include "lightstruct.h"

#include "animationstate.h"
#include "fx.h"
#include "typeinfo.h"
#include "new.h"
#include "gameobjectbase.h"
#include "creaturebase.h"
#include "matrixstruct.h"
struct _modelHeader;
struct _texture;
struct _drawRecord;
class GameObject;
void blockFree(void *p);

#include "spell.h"

struct _worldHeader;
struct RouteBuffer;
extern _worldHeader *world;

void worldPlotRouteCantShoot(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who,
                             RouteBuffer *out, int max);
void worldPlotRouteCanShoot(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who,
                            RouteBuffer *out, int max);
void worldPlotRouteCloseTo(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who,
                           RouteBuffer *out, int max);

// An object that stands for another one: with flag 0x80 its 0x4C field is the node of the real target.
class LinkedObject : public GameObject {
public:
    ListNode *link;             // 0x4C
};

#include "webstrand.h"

// Monster subclasses; only declared so typeid() can name them.
class AntQueen : public Creature {
public:
    char f3C0;
    int f3C4;                   // 0x3C4: cleared as the one-shot states start
    char f3C8;
    int f3CC;                   // 0x3CC
    int f3D0;                   // 0x3D0: frame at which the next evade is due
    float f3D4;                 // 0x3D4: speed of the turn lean
    float f3D8;                 // 0x3D8: the turn lean, following the turn velocity like a spring
    short f3DC;                 // 0x3DC: how far its drawing is turned
    AntQueen(Point3 pos, short h, char **tags);
    GameObject *clone();
    void msg_draw();
    void addTurnAnimation();
    void subTurnAnimation();
    void msg_trigger(int id);
    void msg_hurt(float damage, GameObject *from, int kind);
    void loseBodyPart(int part);
    Point3 findEvadeDestination();
    void setState(int newState);
    void msg_run();
};
class Arenabeast : public Creature {
public:
    int f3C0;                   // 0x3C0: the state it was last asked to go to
    int f3C4;                   // 0x3C4
    bool f3C8;                  // 0x3C8
    int f3CC;                   // 0x3CC
    Arenabeast(Point3 pos, short h, char **tags);
    void msg_draw();
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_trigger(int id);
    void setState(int newState);
    void msg_moveCollision(GameObject **others);
    void msg_run();
};
class CloudGiant : public Creature {
public:
    int f3C0;                   // 0x3C0: when it may cast again
    char f3C4;                  // 0x3C4: it breathes
    int f3C8;                   // 0x3C8: until when
    int f3CC;
    int phase;                  // 0x3D0
    int angry;                  // 0x3D4: picks the other set of animations in some states
    int showCloud;              // 0x3D8: drawn with its second model (the cloud under it) while set
    fxWeaponState cloudState;   // 0x3DC
    item::description d420;     // 0x420
    fxWeaponState swordState;   // 0x468
    item::description attack;   // 0x4A8: the effects of its attacks
    int f4F0;                   // 0x4F0: its lightning flies
    Point3 f4F4;                // 0x4F4: from here
    Point3 f500;                // 0x500: to here
    Point3 f50C;                // 0x50C: its way in a frame
    int f518;                   // 0x518: the lightning
    int sound;                  // 0x51C: the sequence playing (-1 when none)
    CloudGiant(Point3 pos, short h, char **tags, char *name);
    void setState(int toState);
    void msg_draw();
    void msg_trigger(int id);
    void msg_hurt(float damage, GameObject *from, int kind);
    int msg_load(char *buf);
    int msg_save(char *buf);
    void msg_run();
};
class Innoruuk : public Creature {
public:
    void msg_draw();        // first: the key function
    void updateEnemy();
    int hasHammer;              // 0x3C0: while set, its second model is drawn on it
    int dropsHammer;            // 0x3C4: the running animation makes him lose it
    int shocking;               // 0x3C8: shock lines run over him
    int f3CC;                   // 0x3CC
    int hammerGlows;            // 0x3D0
    int f3D4;                   // 0x3D4
    int invulnerable;           // 0x3D8: its tag; the boss meter follows him while this is zero
    ListHead droppedHammer;     // 0x3DC: the Prop that lies on the floor
    int nextBall;               // 0x3E0: no ball of hate before this frame
    int summonFrame;            // 0x3E4: he calls the hammer back after this frame
    int deathFrame;             // 0x3E8: the frame it died in
    int ringRadius;             // 0x3EC: of the ring of his death
    int trail;                  // 0x3F0
    int f3F4;
    Light light;                // 0x3F8
    float lightReach;           // 0x434: how far the light of his hammer reaches
    fxWeaponState hammer;       // 0x438
    item::description attack;   // 0x478: its pad18 is the ambient light offset of the second model
    int voice;                  // 0x4C0: the sound it plays
    void msg_trigger(int id);
    void msg_hurt(float damage, GameObject *from, int kind);
    void deathEffect(GameObject *o, _modelHeader *model, AnimationState *anim, Point3 at, short heading, float scale,
                     float push);
    Innoruuk(Point3 pos, short h, char **tags);
    void setState(int newState);
    void msg_run();
};
struct Matrix34;
class Minion : public Creature {
public:
    ListHead f3C0;              // 0x3C0
    int hasWeapon;              // 0x3C4: draws attachment 0xAC of its model (resource 21, its texture 22)
    ListHead f3C8;              // 0x3C8
    int f3CC;                   // 0x3CC: the state of the last one-shot
    int f3D0;                   // 0x3D0
    int f3D4;                   // 0x3D4
    int f3D8;                   // 0x3D8: a frame
    Minion(Point3 pos, short heading, char **tags);
    void setState(int s);
    void msg_draw();
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_trigger(int id);
    void getSoulAttachMatrix(Matrix34 *out);    // the matrix of the attachment point that carries its soul
    void msg_run();
};
class SuperOrc : public Creature {
public:
    float f3C0;                  // 0x3C0
    bool f3C4;                  // 0x3C4
    int f3C8;                   // 0x3C8
    fxWeaponState fxState;      // 0x3CC: the weapon effect
    item::description attack;   // 0x410
    SuperOrc(Point3 pos, short h, char **tags);
    GameObject *clone();
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_trigger(int id);
    void msg_draw();
    void setState(int newState);
    void superorcSlamEffect(Creature *other, int anim);
    void msg_run();
};
class MummyKing : public Creature {
public:
    MummyKing(Point3 pos, short heading, char **tags);
    int bSpawnSnake();
    int bSpawnMummy();
    void msg_draw();
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_trigger(int id);
    void setState(int newState);
    int weapon;                 // 0x3C0: the resource of its attachment, 0 when it has none
    char pad3C4[0x408 - 0x3C4];
    item::description attack;   // 0x408
    int f450;                   // 0x450
    ListHead f454[4];           // 0x454
    ListHead f464;              // 0x464
    int f468;                   // 0x468
    int f46C;                   // 0x46C
    ListHead f470[4];           // 0x470
    int f480;                   // 0x480: the frame from when it may vanish again
    int f484;                   // 0x484: it has vanished (state 17)
    char f488;                  // 0x488: its next blow is cold, else fire
    void msg_run();
};
class SpiderQueen : public Creature {
public:
    bool f3C0;
    int mode;                   // 0x3C4: 0x10 and 0x11 are the modes it cannot grab in
    Web web;                    // 0x3C8
    int f404[8];
    SpiderQueen(Point3 pos, short h, char **tags);
    GameObject *clone();        // first: the key function
    void setState(int newState);
    void msg_draw();
    void msg_trigger(int id);
    int canGrab();
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_run();
};
class Nightmare;
class UndeadKnight : public Creature {
public:
    ListHead horse;             // 0x3C0: the Nightmare it rides (setHorse)
    ListHead f3C4;              // 0x3C4
    int hasWeapon;              // 0x3C8: draws attachment 0xB4 of its model
    fxWeaponState fxState;      // 0x3CC: the weapon effect
    item::description attack;   // 0x410
    int hasShield;            // 0x458: draws attachment 0xC4
    void setHorse(Nightmare *horse);
    UndeadKnight(Point3, short, char **);
    void setState(int newState);
    GameObject *clone();
    void msg_run();
    void msg_draw();
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_trigger(int id);
};
class VampireLord : public Creature {
public:
    bool f3C0;                  // 0x3C0
    bool hasCustomModel;        // 0x3C4
    bool f3C8;                  // 0x3C8
    bool f3CC;                  // 0x3CC
    int f3D0;                   // 0x3D0
    int f3D4;                   // 0x3D4
    int f3D8;                   // 0x3D8
    int f3DC;                   // 0x3DC
    float f3E0;                  // 0x3E0
    Point3 f3E4;                // 0x3E4
    bool enraged;               // 0x3F0: set once it went into state 0x15
    bool f3F4;                  // 0x3F4
    int f3F8;                   // 0x3F8
    bool f3FC;                  // 0x3FC
    int f400;                   // 0x400
    ListHead f404;              // 0x404
    fxWeaponState fxState;      // 0x408: the weapon effect
    item::description attack;   // 0x448
    _modelHeader *getModel();
    void msg_draw();
    VampireLord(Point3 at, short h, char **tags);
    void setState(int newState);
    void msg_trigger(int id);
    void msg_hurt(float damage, GameObject *from, int kind);
    void convertToBat();
    void convertToLord();
    GameObject *clone();
    void msg_run();
};

int isBoss(GameObject *o);
#include "sqrtf.h"
inline float fabsf(float x) { return __builtin_fabsf(x); }
inline Point3 pointSub(const Point3 &a, const Point3 &b)
{
    Point3 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}
inline float dist2D(const Point3 *a, const Point3 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    return sqrtf(dx * dx + dy * dy);
}
inline float distSq(const Point3 *a, const Point3 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return dx * dx + dy * dy + dz * dz;
}
short iatan2(float y, float x);     // evalhermite3d.cpp
float icos(int a);
float isin(int a);
float ef1Noise(int seed);
extern int frameNm;
void lightSetPrimaryDirectional(Point3 dir, short *color);
void lightSetSecondaryDirectional(Point3 dir, short *color);
void setDirLight(short az, short el, short r, short g, short b, float flicker, bool secondary);
float worldHitscan(_worldHeader *w, Point3 from, Point3 to, float radius, int mask);
Point3 objectFindEmptySpot(Point3 near, int radius, int step, char *found);
float worldHitscanWithObjects(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who,
                              GameObject **hit, int mask, int flags);

void creatureGetParams();
int objectActiveProcessing(GameObject *o, int wasActive, int range);void animResetFramestates(AnimationState *a);
void sleepMonster(GameObject *o);
void wakeMonster(GameObject *o);
void objectIterateRunLists(void (*f)(GameObject *));

namespace creature {
    void sleepMonsters();
    void wakeMonsters();
    int numInRegion(Point3 p, float r);
}
int scriptStart(char *name);
void animSetToEnd(AnimationState *a);
void objectAddToDeleteList(GameObject *o);

long long modelGetActiveChunks(_modelHeader *m, int set);
int DLG_SetMutex();

extern int nmPlayers;
extern char netNetworkMode;
int netPlayerIsConnected(int i);

void modelGetBoundingBox(_modelHeader *m, long what, int *minX, int *minY, int *minZ, int *maxX, int *maxY,
                         int *maxZ);int gameAttackResolver(GameObject *victim, GameObject *attacker, float minDamage, float maxDamage, int kind,
                       int a, int b, int flagsArg, item::description *weapon, bool c);
struct ParticleDef;
extern ParticleDef fxDust;
extern ParticleDef slamParticle asm("slamParticle_004E20D0");  // static in the unit; its initialiser is not decompiled yet
struct FxCreatureState;
struct _drawRecord;
extern _texture *haloTexture1;
extern _texture *haloTexture2;
extern _texture *haloTexture7;
extern _texture *haloTexture8;
void P_FaceSprite(Point3 at, float size, float spin, int r, int g, int b, int a, _texture *tex, short blend,
                  int mode);
void fxRunCreatureGlow(GameObject *o, _modelHeader *m, AnimationState *a, Point3 at, short heading,
                       FxCreatureState *state, float f0, float f1, float f2, short *c0, short *c1, int mode,
                       float scale, int flags);
void lightSetAmbientOffset(short *offset);
void lightSetColorScale(float r, float g, float b);
void lightSetAmbientColor(short *color);
void lightResetOptionalParams();
void matMakeTransYawScale(Matrix34 *m, Point3 at, short yaw, float scale);
_drawRecord *modelDrawShadow(_modelHeader *m, int a, Matrix34 *mat, AnimationState *st, char c);
_drawRecord *modelDraw(_modelHeader *m, _texture *t, int a, Point3 at, Matrix34 *mat, AnimationState *st,
              unsigned long flags, _drawRecord *rec, int b);
extern "C" int sscanf(const char *s, const char *fmt, ...);
int gameIsPaused();
int modelGetNmShadowPoints(_modelHeader *m);
void modelGetShadowPos(_modelHeader *m, AnimationState *a, Point3 at, short heading, int index, Point3 *out,
                       float *outF, Matrix33 *outM, float scale);
extern int levelFlags;
void addEffect(int kind, Point3 at);
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float life);
Point3 wallAndObjectSteering(Creature *c, float reach, float side, GameObject *ignore);
const char *objectSaveGetFromStringPool(int id);
int objectSaveAddToStringPool(const char *s);
void objectRemoveFromRunList(GameObject *o);
void animInitState(AnimationState *a);
void animAdd(AnimationState *a, struct AnimationHeader *h, int mode);void RandomTeleportSpell(GameObject *obj, Point3 *lookAt, float dist);
void objectUpdateInGrid(GameObject *o);
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
float worldFindStandHeight(_worldHeader *w, Point3 p, float radius);
int worldPerturbWater(_worldHeader *w, Point3 at, float radius, float strength);
int worldCheckForWater(_worldHeader *w, Point3 at, float radius, float *depth);
int objectMoveWithWorldCollision(Point3 *pos, Point3 delta, float radius, int mode, Point3 *hit);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
int soundPlaySequence(struct AnimationHeader *h, GameObject *at, float volume);     // returns the sequence's id
void *lumpFindResource(char *lump, char *name);
extern "C" int sprintf(char *buf, const char *fmt, ...);
void animSetToEndFullyBlended(AnimationState *a);

#endif
