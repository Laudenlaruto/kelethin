// Particle emitters placed in the world (units main/worldInitWorld, main/ParticleDef).
#ifndef PARTICLE_H
#define PARTICLE_H

#include "vec.h"
#include "math3d.h"

struct ParticleDef {
    int kind;                   // 0x00: 4 * the particle's behaviour + its life-time class
    int descNm;                 // 0x04: its number in descList, -1 while it has none
    int alive;                  // 0x08: how many of its particles there are
    void (*terminate)(void *);  // 0x0C: called with each particle that dies
    // 0x10..0x50 is the descriptor part, copied into descList (see allocDescriptor)
    int u0, v0;                 // 0x10: lower corner of the sprite cell in the particle texture (1/16 texel); a float in a
                                //       moving-size definition (behaviour 2)
    float gravity;              // 0x18: in 1/256 units, z / 256
    float sizeStep;             // 0x1C: per unit of life
    int u1, v1;                 // 0x20: upper corner of the cell
    ParticleDef *self;          // 0x28
    float size;                 // 0x2C
    float colorStart[4];        // 0x30
    float colorStep[4];         // 0x40: per unit of life
    ParticleDef();
    ParticleDef(int a, int b, int c, int d, int e, int f, int g, int h, float x, float y, float z, int i, int j, int k,
                void (*fn)(void *));
};
void setParticleDef(ParticleDef *def, int a, int b, int c, int d, int e, int f, int g, int h, float x, float y, float z,
                    int i, int j, int k, void (*fn)(void *));

// The state of one particle emitter placed in the world (drawParticleEmitter).
struct ParticleEmitterData {
    unsigned char r, g, b, a, endR, endG, endB, endA; // 0x00
    unsigned short size;        // 0x08: at first
    unsigned short endSize;     // 0x0A: and at last
    short gravity;              // 0x0C
    unsigned char lifeClass;    // 0x0E: 0 to 3: lifeTimes
    unsigned char behaviour;    // 0x0F: 0 to 3
    unsigned char picture;      // 0x10: the cell of the particle texture
    signed char rate;           // 0x11: particles per frame, or the frames between two when negative; 0 = none
    short dx, dy, dz;           // 0x12: where they start, turned by the emitter's heading
    short vx, vy, vz;           // 0x18: their velocity
    short yaw, pitch;           // 0x1E: how the start box and the velocity are turned
    unsigned short sx, sy, sz;  // 0x22: the size of the start box
    short speedSpread;          // 0x28: how much the speed varies
    short angleSpread;          // 0x2A: and the direction
    int onTime;                 // 0x2C: frames it stays off or on (about; 0 = always on)
    int offTime;                // 0x30
    unsigned char mode;         // 0x34: 1 = straight along the axis, 2 = without the mirroring
    char pad35[3];
    int operator==(const ParticleEmitterData &o);
    int nextChange;             // 0x38: the frame in which it goes on or off
    signed char on;             // 0x3C: bit 31 of the polyset's emitter word, while it is drawn
    char pad3D[0x48 - 0x3D];
};

// A slot of the table of distinct emitters of a level: the data, then the room up to the next one (0x98 bytes).
struct ParticleEmitterSlot {
    ParticleEmitterData data;
#ifdef WORLD_SLOTS               // worldtileentitylightscaleinit.cpp: the unit that has the slots
    ParticleDef def;
#else
    char def[sizeof(ParticleDef)]; // 0x48: the ParticleDef made from it (emitterDefs[i] is this address)
#endif
};
extern ParticleEmitterSlot ParticleEmitterArray[16];
extern int nmParticleEmitterRecs;

// One of the 16 particle systems (0x138 bytes); `id` is the handle P_CreateParticleSystem gave out, 0 for a free slot.
struct Matrix34;

// A block of particles (the first word links the blocks of a list).
struct ParticleBlock {
    ParticleBlock *next;
};

// A list of particle blocks (16 bytes), first to last.
struct ParticleList {
    ParticleBlock *first;       // 0x00
    ParticleBlock *last;        // 0x04
    int firstNm;                // 0x08: the first particle in use, in the first block; 1 when empty
    int nextNm;                 // 0x0C: the next free place, in the last block; 0x101 when empty
};

#ifdef PARTICLE_CTORS           // particlespausedinit.cpp: the unit that has the systems
// The lists of a system, empty at first.
struct ParticleLists {
    ParticleList lists[4][4];
    ParticleLists()
    {
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                lists[i][j].first = 0;
                lists[i][j].last = 0;
                lists[i][j].firstNm = 1;
                lists[i][j].nextNm = 0x101;
            }
        }
    }
};
struct ParticleSystem : ParticleLists {
#else
struct ParticleSystem {
    ParticleList lists[4][4];   // 0x000
#endif
    Matrix34 matrix;            // 0x100: where the system sits
    int id;                     // 0x130
    int f134;                   // 0x134
};

extern char particlesPaused;
extern char objectDrawEnable;
#ifndef CUTMODE_DECLARED        // creature.cpp has it as a signed char
extern char cutMode;
#endif
extern int pushLevel;
extern unsigned short P_FrameNum;           // the particle clock; wraps at 0x8000
int gameIsPaused();
void updateTrails(void);
int updatePS(ParticleSystem *ps);           // non-zero while the system still has particles
void P_DeleteParticleSystem(int id);
void matIdent(Matrix34 *m);
void frameNumWrappedPS(ParticleSystem *ps);

extern ParticleBlock *freeBlocks;           // the particle blocks nobody uses
extern ParticleSystem PS[16];
extern ParticleSystem *currentPS;           // the system new particles go to
#ifndef PARTICLE_CTORS
extern ParticleSystem globalSystem;         // the one used outside any opened system
#endif
extern int psSequenceNm;                    // the next handle to give out

struct Matrix34;
void P_DrawParticles(Matrix34 *camera);

// One trail (0x410 bytes); a handle is the slot number (low byte) plus a sequence number in `id`, which is 0 for a free slot.
struct TrailPoint {
    short pos[3];               // 0x00: the position, doubled
    short time;                 // 0x06: the trail's age when the point was added
};

struct Trail {
    TrailPoint points[128];     // 0x000: a ring of points
    short id;                   // 0x400
    short age;                  // 0x402: ticks since it started
    unsigned char tail;         // 0x404: the oldest point in the ring
    unsigned char head;         // 0x405: where the next one goes
    char f406;                  // 0x406
    char flags;                 // 0x407: 1 = frozen, 2 = points come in pairs, 0x10 = its age does not advance
    short lifetime;             // 0x408: in 1/60 s
    unsigned char r, g, b, a;   // 0x40A
    char pad40E;
    unsigned char width;        // 0x40F: a quarter of the width
};
extern Trail trails[64] asm("trail_00780B00");   // retail data without a name yet
extern int trailSequenceNm;                 // the next handle to give out

// One lightning bolt (0x734 bytes); `id` is its handle, and `live` is set while the bolt exists.
struct BoltSegment {            // 0x1C bytes: a point of the fractal line, moving
    Point3 pos;                 // 0x00
    Point3 vel;                 // 0x0C
    int timer;                  // 0x18: frames until it picks a new velocity
};
struct Bolt {
    BoltSegment seg[64];        // 0x000: the points of the line, in the order the recursion visits them
    Point3 from;                // 0x700
    Point3 to;                  // 0x70C
    float amp;                  // 0x718: size of its fractal line
    float jitter;               // 0x71C: scale of the random offset of the points of its fractal line
    Trail *trailA;             // 0x720: the two trails that draw it
    Trail *trailB;              // 0x724
    int endFrame;               // 0x728: the frame it fades out on
    char live;                  // 0x72C
    char depth;                 // 0x72D: levels of its fractal line
    char netStep;               // 0x72E: set when it was started on a true network step
    char pad72F;
    int id;                     // 0x730
};
extern Bolt bolt[20];
short P_StartTrail(int f406, int width, float seconds, int flags, int r, int g, int b, int a);
void P_DeleteTrail(int id);
void P_ExtendTrail(int id, Point3 p);
void P_ExtendSwoosh(int id, Point3 a, Point3 b, float width);
extern int descListMark[32];                // -1 marks a free descriptor
struct ParticleDefHead {        // the first 0x50 bytes of a ParticleDef: what the descriptor list is built from
#ifdef FAYDARK_PC
    char b[sizeof(ParticleDef)];
#else
    char b[0x50];
#endif
};
struct ParticleDesc {           // 0x40 bytes of a definition (from 0x10), as kept in descList
    char b[0x18];
    ParticleDef *self;          // 0x18: the definition it was made from
    char b1C[0x24];
};
void P_Pop(void);
extern ParticleDesc descList[32];

#ifdef PARTICLE_BLOCKS          // for particledef.cpp
// A particle in a block (16 bytes).
struct Particle {
    short x, y, z;                  // 0x00: where it started
    short time;                     // 0x06: when it was added
    short vx, vy, vz;               // 0x08: its velocity, in 1/256 units
    unsigned short ref;             // 0x0E: its descriptor number in the upper bits, 0 once it is gone
};

extern Particle blocks[128][256] asm("block_00700080");      // retail data without a name yet: the particles of each block
extern ParticleBlock blockList[128];        // the link of each block to the next one of its list
#endif
extern int wigglyTab[64][2];                // sin and cos of the 64 steps of a circle, times 5
extern ParticleDef invisible;               // the definition particles of no visible kind use
struct _texture;

// A single camera-facing sprite queued for drawing (0x20 bytes, drawSingleParticles).
struct SingleParticle {
    Point3 pos;                 // 0x00
    float size;                 // 0x0C: half its edge
    float lift;                 // 0x10: how far it is moved towards the camera
    unsigned char r, g, b, a;   // 0x14
    _texture *tex;              // 0x18
    short angle;                // 0x1C
    short spriteFlags;          // 0x1E: 1 turned by `angle`, 2 added to what is behind it (GS_ALPHA 72), 4 drawn in the other pass; those of one value are drawn together
};
extern SingleParticle singleBuffer[0x400];
extern int nmSingle;
float isin(int a);
float icos(int a);
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void P_Clear(void);
void initTrails(void);
void initParticleSystems(void);
void P_Update(void);
void drawParticlesTask(void);
int allocDescriptor(ParticleDef *def);
extern const char D_00463E60[];             // "updateParticles"
extern const char D_00463E70[];             // "drawParticles"
void P_UpdateParticleType(ParticleDef *def, int a, int b, int c, int d, int e, int f, int g, int h, float x, float y,
                          float z, int i, int j, int k, void (*fn)(void *));

// A line queued for drawing (0x24 bytes): two end points, a color at each end, and a width.
struct ParticleLine {
    Point3 from;                // 0x00
    Point3 to;                  // 0x0C
    unsigned char fromColor[4]; // 0x18
    unsigned char toColor[4];   // 0x1C
    float width;                // 0x20
};
extern ParticleLine lineBuffer[128];
extern int nmLines;

// an emitter's definition inside its 0x98-byte slot
struct EmitterDef : public ParticleDef {
    char pad50[0x98 - 0x50];
};
#ifndef FAYDARK_PC
extern EmitterDef emitterDefs[] asm("D_006E9428");     // retail data without a name yet; one per emitter type
#define EMITTER_DEF(n) (&emitterDefs[n])
#else
#define EMITTER_DEF(n) ((ParticleDef *)ParticleEmitterArray[n].def)
#endif
void drawParticleEmitter(Point3 at, ParticleDef *def, ParticleEmitterData *data, int frame, short zero, bool flipX,
                         bool flipY, bool flipZ);

#endif
