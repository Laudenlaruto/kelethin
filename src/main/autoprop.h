// Unit main/AutoProp: only the parts the decompiled functions use so far.
#ifndef AUTOPROP_H
#define AUTOPROP_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "light.h"
#include "creature.h"
#include "particle.h"

// A particle effect with an optional light and halo, switched together. The tags of the object that has it give the parameters
// (particleInit, lightInit).
class AddParticle : public GameObject {
public:
    int number;                 // 0x4C: which one of the object's it is (the number behind its tags' names); -1 = the only one
    int hasParticles;           // 0x50
    int hasLight;               // 0x54
    int hasHalo;                // 0x58
    int particle;               // 0x5C: its particles are switched on
    int once;                   // 0x60: they go off again after a while
    ParticleEmitterData emitter;    // 0x64
    ParticleDef def;            // 0xAC
    int lit;                    // 0xFC: the light is switched on
    Light light;                // 0x100
    int lightTime;              // 0x13C: the frame at which the light's radius changes next
    int lightDir;               // 0x140: 1 = it grows, -1 = it shrinks
    int lightRadius;            // 0x144
    int lightEndRadius;         // 0x148
    int lightMode;              // 0x14C: 0 steady, 1 flickers, 2 swells, 3 jumps
    int lightPeriod;            // 0x150: in frames
    int lightR, lightG, lightB, lightA;     // 0x154
    int haloR, haloG, haloB, haloA;         // 0x164
    int haloSize;               // 0x174
    int haloFlicker;            // 0x178: how much the size changes, as a shift
    int f17C;                   // 0x17C
    int frame;                  // 0x180: of the emitter
    static void *operator new(__SIZE_TYPE__ n) throw() { return blockAlloc(n); }
    AddParticle(Point3 at, char **res);
    AddParticle(Point3 at, char **res, int n);
    virtual void draw(Point3 at, Point3 *offset, int flag);     // 0x88
    virtual void run(Point3 at);                                // 0x90
    virtual void debugReport();                                 // 0x98
    void particleInit(char **res);
    void lightInit(char **res);
    void particleOn(bool on);
    void particleOff();
    int bEdit();
    void lightOn();
    void lightOff();
};

// The scripted props: a model with an animation, found under the names that the constructor makes from the object's name and tags.
class AutoObject : public GameObject {
public:
    char modelName[0x20];       // 0x4C
    char multiwak;              // 0x6C: it has "multiwak" tags, which name further models to draw
    char lumpName[0x23];        // 0x6D
    _modelHeader *model;        // 0x90
    _texture *texture;          // 0x94
    AutoObject(char *name, Point3 pos, short heading, char **res);
    AnimationState anim;        // 0x98
    int fC0;                    // 0xC0: what the animation's marks said in this frame
    long long chunks;           // 0xC8: the chunks of the model that are drawn
    int drawFlags;              // 0xD0: 1 = without a shadow, 2 = fully lit
    void msg_draw();
    void msg_run();
    int msg_save(char *buf);
    int msg_load(char *buf);
    _modelHeader *getModel();
};

struct PropStep {               // one state of an AutoProp
    AnimationHeader *anim;
    int flags;                  // 1 = passable, 2 = its animation loops
};

// A prop that steps through states; subclasses override the two state hooks.
class AutoProp : public AutoObject {
public:
    char vifName[0x20];         // 0xD8: the model and
    char texName[0x20];         // 0xF8: the texture of its pieces
    int f118;                   // 0x118: the player is near
    int f11C;                   // 0x11C: 1 = a door, 2 = a switch, 4 = breakable, 8 = crumbles, 0x10 = poked and 0x40 = triggered it goes to the next state,
                                //        0x20 = no message, 0x80 = goes back to the first state, 0x100 = the pieces go away
    int nmStates;               // 0x120
    int hurting;                // 0x124: a piston is out
    PropStep steps[10];         // 0x128
    int state;                  // 0x178
    int f17C;                   // 0x17C: frames run
    long long stateChunks;      // 0x180: a bit for each state reached: the chunk sets of the model that are active
    int f188;
    int doorId;                 // 0x18C: the world door this prop blocks
    float doorHeight;           // 0x190: its height when it is not sunk or raised
    AutoProp(char *name, Point3 pos, short heading, char **res);
    ~AutoProp();
    virtual void advanceState();        // 0x88
    virtual void setState(int s);       // 0x90
    virtual void setPassableState(bool passable);   // 0x98
    void msg_run();
    void msg_poke(int who);
    void msg_trigger(int id);
    void msg_hurt(float damage, GameObject *from, int kind);
    int msg_save(char *buf);
    int msg_load(char *buf);
    int msg_getPokeName(unsigned short *buf, int n);
};

// A stretch of a state, in frames; to -1 = to the end.
struct LPWindow {
    int lo;
    int hi;
};

// A prop with up to four lights with particles.
class AutoPropLP : public AutoProp {
public:
    AddParticle *made[4];       // 0x198: as built by the constructor
    AddParticle *parts[4];      // 0x1A8
    int tint[4];                // 0x1B8: bit 0 set = the part is run at the prop's position
    LPWindow particleWin[4][10];    // 0x1C8: frames (per part and state) in which the particle is on
    LPWindow lightWin[4][10];       // 0x308: frames in which the light is on
    AutoPropLP(char *name, Point3 pos, short heading, char **res);
    ~AutoPropLP();
    void msg_run();
    void msg_draw();
};

class AutoChest: public AutoObject {
public:
    int opened;                 // 0xD8: 0 = shut, 1 = it opens, 2 = its items are out
    short gold;                 // 0xDC
    int bombTime;               // 0xE0: the frame at which its bomb began to burn
    char bomb;                  // 0xE4: there is a bomb in it
    char bE5;                   // 0xE5
    int openTime;               // 0xE8: the frame at which it is open
    int noTreasure;             // 0xEC: the kind that holds nothing by chance
    char material;              // 0xF0: 0 wood, 1 metal, 2 stone
    AnimationHeader *openAnim;  // 0xF4
    void msg_run();
    void spawnItems();
    int msg_save(char *buf);
    int msg_load(char *buf);
    int msg_getPokeName(unsigned short *buf, int n);
    void msg_poke(int who);
    AutoChest(char *name, Point3 pos, short heading, char **res);
};

// Chest with a light/particle effect.
class AutoChestLP : public AutoChest {
public:
    AddParticle *effect;        // 0xF8
    AutoChestLP(char *name, Point3 pos, short heading, char **res);
    void msg_poke(int who);
    void msg_draw();
    void msg_run();
};

class AutoContainer : public AutoObject {
public:
    _modelHeader *brokenModel;  // 0xD8: its pieces
    _texture *brokenTexture;    // 0xDC
    char vifName[0x20];         // 0xE0: their names
    char texName[0x20];         // 0x100
    char material;              // 0x120: 0 wood, 1 clay, 2 basket
    int contents;               // 0x124: 1 = breakable, 4 = explodes, 8 = cannot be pushed
    float velX;                 // 0x128
    float velY;                 // 0x12C
    int fuse;                   // 0x130: frames until it explodes
    int fuseSound;              // 0x134
    char inWater;               // 0x138: it stands in water
    int state;                  // 0x13C
    GameObject *f140;           // 0x140: owned objects, deleted with the container
    GameObject *f144;           // 0x144
    AutoContainer(char *name, Point3 pos, short heading, char **res);
    ~AutoContainer();
    void msg_run();
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_hurt(float damage, GameObject *from, int kind);
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int n);
    void msg_collision(GameObject *other);
};

class AutoContainerLP : public AutoContainer {
public:
    AddParticle *effect;        // 0x148
    AutoContainerLP(char *name, Point3 pos, short heading, char **res);
    void msg_draw();
    void msg_run();
};

#endif
