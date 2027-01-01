// World water and door globals (unit main/worldInitWorld).
#ifndef WORLD_H
#define WORLD_H

#include "item.h"
#include "math3d.h"
#include "texture.h"
#include "list.h"
#include "lightstruct.h"
#include "animationstate.h"

extern Matrix34 worldCameraMatrix;      // the camera's orientation; the view direction is the third column
extern Point3 worldCameraPos;
extern Point3 worldViewCenter;          // 600 units ahead of the camera

void worldSetViewCenter();

void megatileInit(MegatileRoot *root, void *world);
void megatileGenerate(_worldHeader *world);
extern int megatile_ramkmax;
void _engineCheckStack(const char *file, int line);

// A DMA packet word group of a patch's grid (0x50 bytes).
struct WaterTile {
    int tag;                    // 0x00
    int f04;                    // 0x04
    int f08;                    // 0x08
    int f0C;                    // 0x0C
    short height[32];           // 0x10: a row of the water's heights (smoothPatch)
};

struct WaterPatch {
    char pad00[0x40];
    WaterTile tile[33];         // 0x40
    short velocity[32][32];     // 0xA90: the water's speed per point, cleared by smoothPatch
    _worldHeader *world;        // 0x1290
    int f1294;                  // 0x1294: frame the patch was last wanted (it is given up after 200 frames)
    WaterPatch *next;           // 0x1298
    WaterPatch *prev;           // 0x129C
    WorldEntry *owner;          // 0x12A0: the world entry whose water the patch holds (0 for a free patch)
    char pad12A4[0x12B0 - 0x12A4];
};

// A slot of the world's animation table (0x30 bytes).
struct WorldAnim {
    AnimationState state;       // 0x00: a slot with a count of 0 is free
    int f28;                    // 0x28
    char pad2C[0x04];
};

// A dynamic light: two words of bookkeeping, then the light itself.
struct PolysetHeader;
struct DynamicLight {
    int lastUsed;               // 0x00: drawFrameNm when the slot was last asked for
    PolysetHeader *owner;       // 0x04: the polyset using the slot
    Light light;                // 0x08
};

// What a dynamic light polyset's first word points at (drawWorldDynamicLight): how the light's radius changes over time.
struct DynamicLightData {
    char pad00[0x10];
    unsigned short minRadius;   // 0x10
    unsigned short maxRadius;   // 0x12
    unsigned short type;        // 0x14: 0 = steady, 1 = random, 2 = ramps between the two, 3 = flips, 4 = no light (halo only)
    unsigned short period;      // 0x16: frames between changes
    short color[4];             // 0x18
    unsigned short haloSpin;    // 0x20
    unsigned char haloSpinShift;    // 0x22
    unsigned char haloR, haloG, haloB, haloA;   // 0x23
    signed char halo;           // 0x27: draws a halo sprite
    unsigned char haloSize;     // 0x28
};

struct RouteBuffer;
class GameObject;

// A request in the route queue (0x30 bytes).
struct RouteQueue {
    _worldHeader *world;        // 0x00
    Point3 from;                // 0x04
    Point3 to;                  // 0x10
    float radius;               // 0x1C
    RouteBuffer *buffer;        // 0x20: where the route is written
    int flag;                   // 0x24
    ListHead list;              // 0x28: links the request to the object that asked (empty = nothing to plot)
    int f2C;                    // 0x2C
};

extern RouteQueue routeQueue[128];      // a ring of 128: rqTail is the oldest request
void routePlot(RouteQueue &q);
void worldPlotRouteProcess(int);

extern WorldAnim worldAnimation[64];
extern DynamicLight DynamicLightArray[16];
extern int routeClearStart;
extern int rqHead;                      // the route request queue
extern int rqTail;
extern int worldWaterRainTimer;
extern char routeEnable;
extern char halfFrustumMode;
extern _texture *lightHaloTexture;

struct _texture;
extern _texture *waterTexture;
extern float worldWaterWavyness;
extern float worldWaterBumpAmount;
extern float worldWaterBumpRadius;
extern int worldWaterBumpTimer;
extern int worldWaterAlpha;
extern int worldWaterColor;
extern float worldWaterWavyness2;
extern int worldWaterAlpha2;
extern int worldWaterColor2;

int worldCanPass(_worldHeader *w, Point3 from, Point3 to, float radius, int mask);
void worldFindWaterPatches(_worldHeader *w, Point3 min, Point3 max, PolysetHeader **found, int maxFound);
int worldCheckForWater(_worldHeader *w, Point3 pos, float radius, float *height);
void worldSetWaterProperties(_texture *t);
extern void *mt_dyndat;                 // megatile data, freed with the world
extern void *mt_throwaway;
void worldFreeWorld(_worldHeader *w);
// A frustum plane: normal * point + distance >= 0 is the inside.
struct FrustumPlane {
    Point3 normal;              // 0x00
    float distance;             // 0x0C
};
extern FrustumPlane worldFrustum[6];
extern signed char frustumNormalSign[6][3];     // per plane and axis: which end (0 min, 1 max) of a box is the far one

extern Matrix44 worldViewMatrix;                // camera * projection, for the world, the characters and the world's own objects
extern Matrix44 worldWorldViewMatrix;
void matMakeViewMatrix(Matrix44 *m, float a, float b, float screenZ, float c, float d, float nearZ, float farZ);
void matMakeCharViewMatrix(Matrix44 *m, float a, float b, float screenZ, float c, float d, float nearZ, float farZ);
void matMakeWorldViewMatrix(Matrix44 *m, float a, float b, float screenZ, float c, float d, float nearZ, float farZ);
void matScale(Matrix34 *m, float s);
void worldTransformFrustum(Matrix34 *cam);
void worldSetViewMatricies(Point3 *pos, Matrix34 *cam);

extern FrustumPlane worldClipFrustum[6];        // the same for the clip frustum
extern signed char clipFrustumNormalSign[6][3];

int worldClipCubeToFrustum(float (*box)[2], int mask);
int worldClipCubeToClipFrustum(float (*box)[2], int mask);
void worldClear();
int getDynamicLightNumber(PolysetHeader *ps);

extern WaterPatch *waterPatch;     // the pool of water patches, allocated by worldAllocateWaterPatches
extern int nmWaterPatches;
extern WaterPatch *waterList;      // the patches as a doubly linked list
extern WaterPatch *waterListBack;

void waterInit();
void worldAllocateWaterPatches(int n);

#endif
