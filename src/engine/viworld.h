// VIWorld: the zones of a level with their rooms, and what walks through them.
#ifndef VIWORLD_H
#define VIWORLD_H

#include "viscenefwd.h"
#include "vimath.h"
#include "vicolor.h"
#include "vicontainers.h"
#include "viatmosphere.h"
#include "viradialflora.h"

// Where a resource stands in the file of the level.
struct VIResourceElem {
    unsigned long place;        // 0x00
    unsigned int size;          // 0x08
    unsigned int id;            // 0x0C
};

// The four profiles of the ground around a place, and how much of each.
#ifdef VISCENE_PROFILEKIND       // viscene_view.cpp: retail: not of the same type as a plain number
enum VITerrainKind {};
#endif
struct VITerrainProfileBlend {
#ifdef VISCENE_PROFILEKIND
    VITerrainKind profiles[4];  // 0x00
#else
    int profiles[4];            // 0x00
#endif
    float weights[4];           // 0x10
};

// What the sky and the light are like over a kind of ground.
struct VITerrainProfile {
#ifdef VIWORLD_CTOR             // viworld_ctor.cpp
    VITerrainProfile() { color.Set(0.0f, 0.0f, 0.0f, 0.0f); }
#endif

    float nearClip;             // 0x00
    float farClip;              // 0x04
    VIColor32F color;           // 0x08
    VIAtmosphere::SKYTYPE sky;  // 0x18
    float density;              // 0x1C
    VIAtmosphere::WXTYPE weather;   // 0x20: also the number of the sound track
    float lavastorm;            // 0x24
};

// A new `pass` for every walk: what has its number was seen already.
struct VISceneProxQueryVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VISphere sphere;            // 0x08
    VISceneQuery *query;        // 0x18
};

struct VISceneVisQueryVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VISphere sphere;            // 0x08
    VISceneQuery *query;        // 0x18
    VIWorld *world;             // 0x1C
    VIClipStack *clip;          // 0x20
    int numCorners;             // 0x24
    VIVect3 *corners;           // 0x28
    int numPlanes;              // 0x2C
    VIPlane *planes;            // 0x30
    int depth;                  // 0x34
    int frustumOnly;            // 0x38
};

struct VISceneBBoxQueryVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VIBBox box;                 // 0x08
    VISceneQuery *query;        // 0x20
    VIVect3 corners[8];         // 0x24
};

struct VISceneIntersectVars {
    int pass;                   // 0x00
    VIBBox box;                 // 0x04
    VIScene *scene;             // 0x1C
    VIActorFilter *filter;      // 0x20
    VICollide *collide;         // 0x24
    VIQueryTriList *list;       // 0x28
    VIVect3 corners[8];         // 0x2C
    VISphere sphere;            // 0x8C
};

struct VISceneInsertVars {
    int pass;                   // 0x00
    VIActor *actor;             // 0x04
    int zone;                   // 0x08
    VIScene *scene;             // 0x0C
    VIVect3 corners[8];         // 0x10
    VISphere sphere;            // 0x70
};

struct VIScenePickVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VISceneFilter *filter;      // 0x08
    VIPickSegment *segment;     // 0x0C
    VIRaster *raster;           // 0x10
    VIVect3 from;               // 0x14
    VIVect3 to;                 // 0x20: nearer after every hit
};

struct VISceneCollVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VISceneFilter *filter;      // 0x08
    VICollSphere *sphere;       // 0x0C
    VICollide *collide;         // 0x10
    VIVect3 from;               // 0x14
    VIVect3 to;                 // 0x20: nearer after every hit
    float radius;               // 0x2C
};

struct VISceneCollRayVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VISceneFilter *filter;      // 0x08
    VICollRay *ray;             // 0x0C
    VICollide *collide;         // 0x10
    VIVect3 from;               // 0x14
    VIVect3 to;                 // 0x20: nearer after every hit
};

struct VISceneEmitterQueryVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VICamera *camera;           // 0x08
    VISphere sphere;            // 0x0C
    VIEmitterQuery *query;      // 0x1C
};

struct VISceneStreamVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VIDictionary *dictionary;   // 0x08
    VIRaster *raster;           // 0x0C
    int unknown10;
    VICollide *collide;         // 0x14
    VILoader *loader;           // 0x18
    int archive;                // 0x1C: of the loader
    int zone;                   // 0x20: whose things are loaded, -1 for none
};

// Things within the first distance come in, those beyond the second go out.
struct VISceneStreamRadialVars : public VISceneStreamVars {
    float zoneIn;               // 0x24
    float zoneOut;              // 0x28
    float staticsIn;            // 0x2C
    float staticsOut;           // 0x30
    float radius;               // 0x34: how far the walk goes
    VIVect3 location;           // 0x38
};

struct VISceneBBoxStreamVars : public VISceneStreamVars {
    VIBBox in;                  // 0x24
    VIBBox out;                 // 0x3C
    VIVect3 corners[8];         // 0x54
};

struct VISceneRendVars {
    int pass;                   // 0x00
    VIScene *scene;             // 0x04
    VIWorld *world;             // 0x08
    VICamera *camera;           // 0x0C
    VIRaster *raster;           // 0x10
    VIClipStack *clip;          // 0x14
    int numCorners;             // 0x18: of what is seen through
    VIVect3 *corners;           // 0x1C
    int numPlanes;              // 0x20
    VIPlane *planes;            // 0x24
    int depth;                  // 0x28
    int byPortals;              // 0x2C
    int zone;                   // 0x30
    float farClip;              // 0x34
};

// A door: a polygon of the room's corners, and the room behind it.
struct VIZonePortal {
    VIPlane plane;              // 0x00
    int first;                  // 0x10: of its corners
    int count;                  // 0x14
    int room;                   // 0x18: the one behind it
    unsigned int flags;         // 0x1C: 1 while one looks through it
};

class VIZoneRoom {
public:
    VIZoneRoom();
    int Clear();
    int CalcPortalPlane(int index);
    ~VIZoneRoom();
    int Init(int newPortals, int newVertices, unsigned int newSprite, unsigned int newPalette, VIBBox &newBounds);
    int DestRoom(int index);
    int Begin();
    int Vertex(VIVect3 &v);
    int End();
    int CalcDataSize();
    int Allocate();

    bool Exists() const { return !(flags & 1); }

    unsigned int flags;         // 0x00: 1 none, 2 proxy, 4 holds its palette, 8 and 32 its tables are read, 16 its actors have sprites
    VIBBox bounds;              // 0x04
    int sprite;                 // 0x1C: -1 for none
    int stamp;                  // 0x20: of the last streaming
    int renderStamp;            // 0x24
    unsigned int spriteID;      // 0x28
    int spriteTransfer;         // 0x2C: -1 for none
    unsigned int paletteID;     // 0x30
    int paletteTransfer;        // 0x34: -1 for none
    int tableTransfer;          // 0x38: -1 for none
    VIArray<ptrint> actors;     // 0x3C
    VIArray<int> statics;       // 0x44
    int portalCount;            // 0x4C: so far, while they come in
    int portalMax;              // 0x50
    int vertexCount;            // 0x54: so far
    int vertexMax;              // 0x58
    VIZonePortal *portals;      // 0x5C
    VIVect3 *vertices;          // 0x60: the corners of all doors, one after the other
    int destRoom;               // 0x64: for the next door, -1 for none
    ptrint first;               // 0x68: VIScene::VISceneOccup
    ptrint last;                // 0x6C
    int dataSize;               // 0x70
    char *data;                 // 0x74: the memory of the two arrays
};

struct VIZoneNode {
    // How far it is in front of the plane.
    float Dist(const VIVect3 &p) const { return p.Dot(plane.n) + plane.d; }
    int Front() const { return front; }
    int Back() const { return back; }

    VIPlane plane;              // 0x00
    unsigned int front;         // 0x10
    unsigned int back;          // 0x14
};

struct VIZoneLeaf {
    int room;                   // 0x00
    unsigned int flags;         // 0x04
};

class VIZoneTree {
public:
    VIZoneTree();
    ~VIZoneTree();
    int Init(int numNodes, int numLeaves);
    int Clear();

    VIArray<VIZoneNode> nodes;  // 0x00
    VIArray<VIZoneLeaf> leaves; // 0x08
};

struct VIZoneStaticTableElem {
    unsigned long table;        // 0x00: its place in the file, -1 for none
    unsigned int tableSize;     // 0x08
    unsigned long second;       // 0x10
    unsigned int secondSize;    // 0x18
};

class VIZone {
public:
    VIZone();
    ~VIZone();
    int Init();
    int Clear();
    int ResetToProxy(VIScene &scene);
    int RenderByVolume(int node, VISceneRendVars &vars);
    int SetPretranslations(VIRaster &raster, VICamera &camera);
    int Collide(VISceneCollVars &vars);
    int Collide(int node, VISceneCollVars &vars);
    int CollideRoom(int room, VISceneCollVars &vars);
    int Collide(VISceneCollRayVars &vars);
    int Collide(int node, VISceneCollRayVars &vars);
    int CollideRoom(int room, VISceneCollRayVars &vars);
    int InsertActor(int node, VISceneInsertVars &vars);
    int RenderRoom(int room, VISceneRendVars &vars);
    int RenderThroughPortals(int room, VISceneRendVars &vars);
    int FindLeaf(const VIVect3 &p) const;
    int Pick(VIScenePickVars &vars);
    int Pick(int node, VIScenePickVars &vars);
    int PickRoom(int room, VIScenePickVars &vars);
    int Stream(int node, VISceneStreamRadialVars &vars);
    int StreamLeaf(int leaf, VISceneStreamRadialVars &vars);
    int Stream(int node, VISceneBBoxStreamVars &vars);
    int StreamLeaf(int leaf, VISceneBBoxStreamVars &vars);
    int StreamRoomIn(int room, VISceneStreamVars &vars);
    int StreamRoomHalt(int room, VISceneStreamVars &vars);
    int StreamRoomStaticsIn(int room, VISceneStreamVars &vars);
    int StreamRoomStaticsHalt(int room, VISceneStreamVars &vars);
    int StreamRoomStaticsOut(int room, VISceneStreamVars &vars);
    int Find(unsigned int resource, unsigned long &place, unsigned int &size);
    int Collide(int node, VIEnvRay &ray, VIVect3 &start, VIVect3 &end);
    int QueryProximal(int node, VISceneProxQueryVars &vars);
    int QueryProximalRoom(int room, VISceneProxQueryVars &vars);
    int QueryVisible(int node, VISceneVisQueryVars &vars);
    int QueryThroughPortals(int room, VISceneVisQueryVars &vars);
    int QueryVolume(int node, VISceneBBoxQueryVars &vars);
    int QueryEmitters(int node, VISceneEmitterQueryVars &vars);
    int QueryIntersection(VISceneIntersectVars &vars);
    int QueryIntersection(int node, VISceneIntersectVars &vars);
    int QueryIntersectionRoom(int room, VISceneIntersectVars &vars);
    int RenderByVolume(VISceneRendVars &vars, int zone);
    int RenderLeaf(int leaf, VISceneRendVars &vars);
    int CollideLeaf(int leaf, VISceneCollVars &vars);
    int CollideLeaf(int leaf, VISceneCollRayVars &vars);
    int InsertActor(VISceneInsertVars &vars);
    int PickLeaf(int leaf, VIScenePickVars &vars);
    int Stream(VISceneStreamRadialVars &vars);
    int Stream(VISceneBBoxStreamVars &vars);
    int StreamRoomOut(int room, VISceneStreamVars &vars);
    int Load(unsigned int id, int a, VILoader &loader, int b);
    int Collide(VIEnvRay &ray, VIVect3 &hit, VIVect3 &normal);
    int CollideLeaf(int leaf, VIEnvRay &ray, VIVect3 &start);
    int QueryProximal(VISceneProxQueryVars &vars);
    int QueryProximalLeaf(int leaf, VISceneProxQueryVars &vars);
    int QueryVisible(VISceneVisQueryVars &vars);
    int QueryVisibleLeaf(int leaf, VISceneVisQueryVars &vars);
    int QueryVisibleRoom(int room, VISceneVisQueryVars &vars);
    int QueryVolume(VISceneBBoxQueryVars &vars);
    int QueryVolumeLeaf(int leaf, VISceneBBoxQueryVars &vars);
    int QueryVolumeRoom(int room, VISceneBBoxQueryVars &vars);
    int QueryEmitters(VISceneEmitterQueryVars &vars);
    int QueryEmittersLeaf(int leaf, VISceneEmitterQueryVars &vars);
    int QueryEmittersRoom(int room, VISceneEmitterQueryVars &vars);
    int QueryIntersectionLeaf(int leaf, VISceneIntersectVars &vars);

    VIArray<VIZoneRoom> &Rooms() { return rooms; }
    VIArray<VIVect3> &PreTranslations() { return preTranslations; }
    VIZoneRadialFlora &Flora() { return flora; }
    VIArray<VIResourceElem> &Resources() { return resources; }

    static VIMatrix44 IdentityMatrix;

    int flags;                  // 0x000
    unsigned long id;           // 0x008
    unsigned long resourceID;   // 0x010
    unsigned int size;          // 0x018: in the file
    int transfer;               // 0x01C: -1 for none
    VIVect3 origin;             // 0x020
    VIBBox bounds;              // 0x02C
    VIZoneTree tree;            // 0x044
    VIArray<VIVect3> preTranslations;   // 0x054
    VIArray<VIZoneRoom> rooms;  // 0x05C
    VIArray<VIResourceElem> resources;  // 0x064
    VIArray<VIZoneStaticTableElem> statics; // 0x06C
    VIZoneRadialFlora flora;    // 0x074
    VIMatrix44 toWorld __attribute__((aligned(16)));    // 0x090
    VIVect3 translations[32];   // 0x0D0
};

struct VIWorldNode {
    // How far it is in front of the plane.
    float Dist(const VIVect3 &p) const { return p.Dot(plane.n) + plane.d; }

    VIPlane plane;              // 0x00
    unsigned int front;         // 0x10
    unsigned int back;          // 0x14
};

struct VIWorldLeaf {
    int zone;                   // 0x00
};

struct VIWorldRegion {
    VIWorldRegion() { kind = 0; }

    unsigned char kind;         // 0x00: which VITerrainProfile
};

class VIWorldTree {
public:
    VIWorldTree();
    ~VIWorldTree();
    int Init(int numNodes, int numLeaves);
    int Clear();

    const VIArray<VIWorldNode> &Nodes() const { return nodes; }

    VIArray<VIWorldNode> nodes; // 0x00
    VIArray<VIWorldLeaf> leaves;    // 0x08
    int stamp;                  // 0x10: one more after every walk
};

class VIWorld {
public:
    VIWorld();
    int Init(int numZones, int newRows, int newColumns, int newLayers, float newSize, const VIVect3 &newOrigin, const VIBBox &newBounds);
    int SetProfiles();
    int CalcTerrainCell(const VIVect3 &pos, int &row, int &col) const;
    int CalcTerrainCellBVolume(int row, int col, VIBBox &box) const;
    int CalcProfileBlend(const VIVect3 &at, VITerrainProfileBlend &blend);
    int RenderByFrustum(VISceneRendVars &vars);
    int RenderByPortals(VISceneRendVars &vars);
    int RenderByVolume(int node, VISceneRendVars &vars);
    int Collide(int node, VISceneCollVars &vars);
    int Collide(int node, VISceneCollRayVars &vars);
    int InsertActor(int node, VISceneInsertVars &vars);
    int Pick(int node, VIScenePickVars &vars);
    int Stream(int node, VISceneStreamRadialVars &vars);
    int StreamLeaf(int leaf, VISceneStreamRadialVars &vars);
    int Stream(int node, VISceneBBoxStreamVars &vars);
    int StreamLeaf(int leaf, VISceneBBoxStreamVars &vars);
    int FindLeaf(const VIVect3 &at, int &zone, int &leaf) const;
    int Collide(int node, VIEnvRay &ray, VIVect3 &start, VIVect3 &end);
    int QueryProximal(int node, VISceneProxQueryVars &vars);
    int QueryVisibleBySphere(VISceneVisQueryVars &vars);
    int QueryVisibleWithPortals(VISceneVisQueryVars &vars);
    int QueryVisible(int node, VISceneVisQueryVars &vars);
    int QueryVolume(int node, VISceneBBoxQueryVars &vars);
    int QueryEmitters(int node, VISceneEmitterQueryVars &vars);
    int QueryIntersection(int node, VISceneIntersectVars &vars);
    ~VIWorld();
    int Clear();
#ifdef VIWORLD_ISEMPTY          // viworld_2.cpp, which has the function itself; retail expands it everywhere else
    int IsEmpty();
#else
    int IsEmpty() { if (tree.nodes.size || tree.leaves.size) return 0; return 1; }
#endif
    int GetTerrainProfile(int row, int col) const;
    int CalcTerrainProfile(const VIVect3 &pos) const;
    int RenderByVolume(VISceneRendVars &vars);
    int Collide(VISceneCollVars &vars);
    int Collide(VISceneCollRayVars &vars);
    int InsertActor(VISceneInsertVars &vars);
    int Pick(VIScenePickVars &vars);
    int Stream(VISceneStreamRadialVars &vars);
    int Stream(VISceneBBoxStreamVars &vars);
    int Collide(VIEnvRay &ray);
    int QueryProximal(VISceneProxQueryVars &vars);
    int QueryVisible(VISceneVisQueryVars &vars);
    int QueryVolume(VISceneBBoxQueryVars &vars);
    int QueryEmitters(VISceneEmitterQueryVars &vars);
    int QueryIntersection(VISceneIntersectVars &vars);

    VIArray<VIWorldRegion> &Regions() { return regions; }

    VIBBox bounds;              // 0x00
    int rows;                   // 0x18: along z, as VIScene::GetWorldGridNumRows() names them
    int columns;                // 0x1C: along x
    float size;                 // 0x20: of a square with one zone
    VIVect3 origin;             // 0x24
    int cells;                  // 0x30: of the ground in a zone, in each direction
    VIWorldTree tree;           // 0x34
    VIArray<VIZone> zones;      // 0x48
    VIArray<VIWorldRegion> regions; // 0x50: of the cells
    VITerrainProfile profiles[22];  // 0x58
};

#endif
