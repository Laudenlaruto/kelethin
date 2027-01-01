// Unit main/worldInitWorld: world setup and queries.
#define WORLD_DOOR_ANGLE_UNION
#define PACKET_BUILDER
#include "../ptrint.h"
#include "prop.h"
#include "texture.h"
#include "world.h"
#include "vec.h"
#include "light.h"          // lightDeactivate
#include "particle.h"
#include "trigger.h"        // map::earlyInit
#include "objectlists.h"    // worldClipMotion
inline int minInt(int a, int b) { return a < b ? a : b; }

extern float farClip;
void worldSetFrustum(float, float, float, float);
void worldSetDoorCollision(_worldHeader *w, int door, int on);

extern signed char cutSkipMode;

extern int collisionFrame;
void makeCollisionList(_worldHeader *w, float minX, float minY, float maxX, float maxY, collisionPart **out, int max);
extern "C" float floorf(float);
extern "C" float ceilf(float);

extern int collisionFrame;
void makeCollisionList(_worldHeader *w, float minX, float minY, float maxX, float maxY, collisionPart **out, int max);
float worldFindPointHeight(_worldHeader *w, Point3 p);

extern int drawFrameNm;
extern int frameNm;

extern unsigned int eRandState;

// A random number, 0..0xFFFF.
static inline unsigned short rand16()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

extern short texmapstart;          // first cell of the level's grid of texture pages
extern short texmapend;
extern short texmap[0xC80];         // texture page of each grid cell (100 cells per row)

void texLoadAlwaysLoadedPages();

void worldPlotRouteProcess(int)
{
    if (frameNm & 1)
        return;
    int tail = rqTail;
    int i = tail;
    int head = rqHead;
    if (head == tail)
        return;
    if (routeQueue[tail].list.first == 0) {
        do {
            i = (i + 1) & 0x7F;
            rqTail = i;
            if (head == i)
                return;
        } while (routeQueue[i].list.first == 0);
        tail = i;
    }
    while (head != tail) {          // one route a frame
        routePlot(routeQueue[tail]);
        break;
    }
}

extern "C" float tanf(float x);
extern float worldScrz;             // distance of the screen plane
extern Point3 viewFrustum[6];       // the side planes' normals (x, y, z), unit length: left, right, top, bottom, near, far
extern Point3 clipViewFrustum[6];

extern float worldScrz;

extern "C" float floorf(float);

extern int collisionFrame;          // bumped by each query: marks the parts already listed

extern "C" float ceilf(float);

#include "waterpolyset.h"
extern "C" void waterStep(short *height, short *velocity, char *bits);      // retail's static helper: one step of the water

extern ParticleDef rainSplashParticle asm("rainSplashParticle_006EBAF0");   // retail data without a name yet
extern ParticleDef droplet;
extern unsigned long long *glistp;
_drawRecord *drawAddToList(void *list, int priority, _texture *tex, _drawRecord *rec, int flag);

void texCacheData(_texture *t, int page);
extern signed char worldLastDrawSucceded;

// A node of the walk of worldPrecacheWorld: the tree node, the planes of the frustum still to be tested, its box.
struct PrecacheNode {
    short *node;                    // 0x00
    int mask;                       // 0x04
    float box[3][2];                // 0x08
};

extern char worldDrawEnable;
extern char modelClippingOn;
extern int GLISTSIZE;
extern unsigned long long *gstart;
extern unsigned long long *glistp;
void drawWorldPolyset(_worldHeader *w, PolysetHeader *ps, int clip);

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0,
            unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1, float width);

void worldPlotRouteSetEnable(int enable) { routeEnable = enable; }
void worldSetHalfFrustumMode(int mode) { halfFrustumMode = mode; }
void worldSetLightHaloTexture(_texture *t) { lightHaloTexture = t; }
int ReportParticleEmitterTweekValues() { return 1; }
int CopyParticleEmitterValues() { return 1; }
int DynamicLightReportTweekValues() { return 1; }
int CopyDynamicLightValues() { return 1; }

void worldRunWater(_worldHeader *w);
struct WaterPolysetData;
void smoothPatch(_worldHeader *w, WaterPolysetData *ps);

// The horizontal part of a point.
static inline void setXY(Point3 &p, float x, float y)
{
    p.x = x;
    p.y = y;
}

static inline void setXY(Point2 &p, float x, float y)
{
    p.x = x;
    p.y = y;
}

static inline Point2 operator*(const Point2 &a, float s) { return Point2(a.x * s, a.y * s); }

static inline Point2 &operator+=(Point2 &a, const Point2 &b)
{
    a.x += b.x;
    a.y += b.y;
    return a;
}

// Exact, but held back: the five minima and maxima are the min.s/max.s helper (inline assembly). Retail has the operands in the order of the
// arguments each time (from first); in C++ (431/445) GCC orders them and the four box sides otherwise.
// Moves a circle of `radius` from `from` by `delta` through the height grids of the polysets near it and returns the fraction (0..1) of
// the motion that is free; with `normal` it also gives the horizontal direction away from the sample that stopped it. The circle is
// tested against every grid sample that is not lower than the start (minus 12 units): `mask` bits in a sample make it a wall (0x7D00).
static inline float minF(float a, float b)
{
#ifdef FAYDARK_PC
    return a < b ? a : b;
#else
    float r;
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}

static inline float maxF(float a, float b)
{
#ifdef FAYDARK_PC
    return a > b ? a : b;
#else
    float r;
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}

static inline void vecAdd(Point3 &r, const Point3 &a, const Point3 &b)
{
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
}

static inline void vecScale(Point3 &r, const Point3 &a, float s)
{
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
}

// A plane's normal times a vector.
static inline float planeDot(const FrustumPlane &p, const Point3 &v)
{
    return p.normal.x * v.x + p.normal.y * v.y + p.normal.z * v.z;
}

// Exact, but held back: the two minima are the min.s helper (inline assembly); retail has the constant first (0x176ed4). `unit` is never
// read; retail makes the copy all the same (0x176fa0, sp+0x40).
// Whether something of the given radius can walk from `from` to `to` (only x and y count): the way is tried in steps of up
// to 24 units (twice the radius at most); a step that is blocked is retried once with a short step of 3, and a second block
// ends it.
static inline void setXYZ(Point3 &p, float x, float y, float z)
{
    p.x = x;
    p.y = y;
    p.z = z;
}

static inline float lengthXY(const Point3 &p)
{
    return sqrtf(p.x * p.x + p.y * p.y);
}

static inline void clearPolysetFlags(_worldHeader *w, int polyset, int mask)
{
    w->polysets[polyset].flags &= ~mask;
}

// How many 128 KB blocks the texture page of the grid cell (x, y) takes; 0 outside the grid or the level's pages.
// (n is the cell first, then its page.)
int getSegmentBlocks(_worldHeader *w, int x, int y)
{
    int n = y * 100 + x;
    if (n < texmapstart)
        return 0;
    if (n > texmapend)
        return 0;
    n = texmap[n - texmapstart];
    if (n < w->firstPage || n > w->lastPage)
        return 0;
    return (w->pages[n - w->firstPage].size + 0x1FFFF) / 0x20000;
}

// Doors nobody took stay shut: their collision is switched back on.
void worldDeactivateUntakenDoors(_worldHeader *w)
{
    int i = 0;
    if (w->numDoors > 0) {
        do {
            if ((w->doors[i].flags & 1) == 0)
                worldSetDoorCollision(w, i, 0);
            i++;
        } while (i < w->numDoors);
    }
}

void worldReleaseDoor(_worldHeader *w, int door)
{
    if (door >= 0)
        w->doors[door].flags &= 0xFFFE;
}

// Turns the collision of a door's polyset on (on != 0) or off.
void worldSetDoorCollision(_worldHeader *w, int door, int on)
{
    if (door < 0)
        return;
    if (on)
        w->polysets[w->doors[door].polyset].flags &= 0xFFFD;
    else
        w->polysets[w->doors[door].polyset].flags |= 2;
}

int worldGetDoorHeight(_worldHeader *w, int door)
{
    if (door < 0)
        return 0;
    return w->polysets[w->doors[door].polyset].height;
}

void worldSetDoorHeight(_worldHeader *w, int door, float h)
{
    if (door >= 0)
        w->polysets[w->doors[door].polyset].height = (int)h;
}

// Lights (on != 0) or clears the flash flag of the entries of a door.
void worldSetDoorFlash(_worldHeader *w, int door, int on)
{
    if (door < 0)
        return;
    for (int i = 0; i < w->doors[door].count; i++) {
        WorldEntry *e = &w->entries[w->doors[door].first + i];
        if (on)
            e->flags |= 0x100;
        else
            e->flags &= ~0x100;
    }
}

// Queues a request to plot a route from `from` to within radius of `to` for obj, which gets msg_route(0) at once when
// the queue is full. The route will be written to buf.
void worldPlotRouteCloseTo(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *obj, RouteBuffer *buf, int flag)
{
    if (((rqHead + 1) & 0x7F) == rqTail) {
        obj->msg_route(0);
        return;
    }
    if (radius < 24.0f)
        radius = 24.0f;
    routeQueue[rqHead].world = w;
    routeQueue[rqHead].from = from;
    routeQueue[rqHead].to = to;
    routeQueue[rqHead].radius = radius;
    listOnewayLink(&routeQueue[rqHead].list, &obj->list00, obj);
    routeQueue[rqHead].buffer = buf;
    routeQueue[rqHead].flag = flag;
    routeQueue[rqHead].f2C = 0;
    rqHead = (rqHead + 1) & 0x7F;
}

// Queues a request to plot a route to a spot from which `to` can be shot (f2C = 1); obj gets msg_route(0) when the queue
// is full.
void worldPlotRouteCanShoot(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *obj, RouteBuffer *buf, int flag)
{
    if (((rqHead + 1) & 0x7F) == rqTail) {
        obj->msg_route(0);
        return;
    }
    routeQueue[rqHead].world = w;
    routeQueue[rqHead].from = from;
    routeQueue[rqHead].to = to;
    routeQueue[rqHead].radius = radius;
    listOnewayLink(&routeQueue[rqHead].list, &obj->list00, obj);
    routeQueue[rqHead].buffer = buf;
    routeQueue[rqHead].flag = flag;
    routeQueue[rqHead].f2C = 1;
    rqHead = (rqHead + 1) & 0x7F;
}

// The same for a spot from which `to` cannot be shot (f2C = 2).
void worldPlotRouteCantShoot(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *obj, RouteBuffer *buf, int flag)
{
    if (((rqHead + 1) & 0x7F) == rqTail) {
        obj->msg_route(0);
        return;
    }
    routeQueue[rqHead].world = w;
    routeQueue[rqHead].from = from;
    routeQueue[rqHead].to = to;
    routeQueue[rqHead].radius = radius;
    listOnewayLink(&routeQueue[rqHead].list, &obj->list00, obj);
    routeQueue[rqHead].buffer = buf;
    routeQueue[rqHead].flag = flag;
    routeQueue[rqHead].f2C = 2;
    rqHead = (rqHead + 1) & 0x7F;
}

void worldSetFarClip(float f)
{
    if (f > 1800.0f)
        f = 1800.0f;
    farClip = f;
}

// (Re)allocates the pool of water patches: n patches, none when n is 0.
void worldAllocateWaterPatches(int n)
{
    if (waterPatch) {
        memFree(waterPatch);
        waterPatch = 0;
        nmWaterPatches = 0;
    }
    if (n) {
        waterPatch = (WaterPatch *)memAlloc(n * sizeof(WaterPatch), "water patches");
        nmWaterPatches = n;
        waterInit();
    }
}

// Sets the water's look (wave size, bump size, alpha, color) and, in levels with flag 8, clears the 0x80 bytes of water
// data of every entry that has bit 7 set.
void worldSetWaterProperties(_texture *t)
{
    waterTexture = t;
    worldWaterWavyness = 0.0046875f;
    worldWaterBumpAmount = 41.0f;
    worldWaterBumpRadius = 10.0f;
    worldWaterBumpTimer = 4;
    worldWaterAlpha = 0x66;
    worldWaterColor = 0x6D6B5F;
    if (levelFlags & 8) {
        for (int i = 0; i < world->numEntries; i++) {
            if (world->entries[i].flags & 0x80)
                memset(world->entries[i].data->waterBits, 0xFF, 0x80);
        }
    }
}

// Whether there is water within radius of pos (from the floor up to 60 units above): the height of the first patch is
// stored in *height when asked for.
int worldCheckForWater(_worldHeader *w, Point3 pos, float radius, float *height)
{
    PolysetHeader *found[4];
    Point3 min(pos.x - radius - 1.0f, pos.y - radius - 1.0f, pos.z - 1.0f);
    Point3 max(pos.x + radius + 1.0f, pos.y + radius + 1.0f, pos.z + 60.0f);
    worldFindWaterPatches(w, min, max, found, 2);
    if (height && found[0])
        *height = found[0]->box.min.z;
    return found[0] != 0;
}

void worldRunWaterTask()
{
    if (world)
        worldRunWater(world);
}

void worldInit()
{
    farClip = 1800.0f;
    worldSetFrustum(50.0f, 1.33f, 80.0f, 1.0f);
}

// Projects a world position to the 640 x 480 screen: out = (x, y, depth) in camera space, then pixels.
void worldWorldToScreen(Point3 *out, Point3 *in)
{
    matTransform(out, &worldCameraMatrix, in);
    out->x = out->x * 1.820951f / out->z * 320.0f + 320.0f;
    out->y = out->y * 2.0f / out->z * 240.0f + 240.0f;
}

// Turns a freshly loaded world file into a world: every offset in the header becomes an address, the height maps of the
// doors are marked, the level's .tex file gives the pages' places, the emitters of the level are collected (one set of
// particle data per distinct emitter), and the texture grid or the megatiles are set up. Returns the megatile offset
// (cellListBase) for a megatiled world, else 0.
int worldInitWorld(_worldHeader *w)
{
    char texBuf[0x5040];
    char texName[112];
    if (w->tree)
        RELOCATE(short, w->tree, w);
    RELOCATE(WorldEntry, w->entries, w);
    if (w->gridCells) {
#ifdef FAYDARK_PC
        FILE_RELOCATE(w->gridCells, w);
        FILE_POINTER(short) *p = w->gridCells;
        int n = w->gridH * w->gridW;
#else
        short **p = (short **)((char *)w->gridCells + (ptrint)w);
        int n = w->gridH * w->gridW;
        w->gridCells = p;
#endif
        for (int i = 0; i < n; i++) {
#ifdef FAYDARK_PC
            FILE_RELOCATE(*p, (char *)w + w->cellListBase);
#else
            *p = (short *)((ptrint)*p + (ptrint)w + w->cellListBase);
#endif
            p++;
        }
    }
    if (w->polysets) {
        RELOCATE(WorldPolyset, w->polysets, w);
        for (int i = 0; i < w->numPolysets; i++)
            RELOCATE(HeightMap, w->polysets[i].map, w);
    }
    if (w->pathCells)
        RELOCATE(int, w->pathCells, w);
    if (w->f4C)
        RELOCATE(char, w->f4C, w);
    if (w->doors) {
        RELOCATE(WorldDoor, w->doors, w);
        for (int i = 0; i < w->numDoors; i++) {
            WorldPolyset *ps = w->polysets + w->doors[i].polyset;
            HeightMap *m = ps->map;
            unsigned short *samples = (unsigned short *)m->samples;
            int cells = m->width * m->height;
            for (int k = 0; k < cells; k++) {
                int v = samples[k];
                if (v & 1)
                    samples[k] = (v & 0xF) + 0x7D00;
            }
            m->maxH = 2000;
        }
    }
    RELOCATE(TexPageInfo, w->pages, w);
    int *t = (int *)texBuf;
    while ((ptrint)t & 0x3F)
        t++;
    sprintf(texName, "%s.tex", engineCurrentLevelName);
    cdLoad(texName, t, 0x5000, 0);
    t++;
    if (t[0]) {
        for (int i = 0; i < w->lastPage - w->firstPage + 1; i++) {
            w->pages[i].offset = 0;
            w->pages[i].size = 0x40;
        }
        while (t[0] != -1 && t[0] != -2) {
            w->pages[t[0] - w->firstPage].offset = t[1];
            w->pages[t[0] - w->firstPage].size = t[2];
            t += 3;
        }
    }
    if (t[0] == -2)
        megatile_ramkmax = 0x3C00;
    nmParticleEmitterRecs = 0;
    for (int i = 0; i < 16; i++) {
        lightDeactivate(&DynamicLightArray[i].light);
        DynamicLightArray[i].owner = 0;
        DynamicLightArray[i].lastUsed = 0;
    }
    if (w->mapTiles)
        RELOCATE(char, w->mapTiles, w);
    for (int i = 0; i < w->numEntries; i++) {
        RELOCATE(WorldEntryData, w->entries[i].data, w);
        WorldEntry *e = &w->entries[i];
        ParticleEmitterData *em = (ParticleEmitterData *)(WorldEntryData *)e->data;
        if (e->flags & 0x80)
            continue;
        if (e->flags & 0x4000) {
            if (nmParticleEmitterRecs < 16) {
                int j = 0;
                while (j < nmParticleEmitterRecs) {
                    if (*em == ParticleEmitterArray[j].data)
                        break;
                    j++;
                }
                w->entries[i].f04 = j;
                if (j == nmParticleEmitterRecs) {
                    P_UpdateParticleType((ParticleDef *)ParticleEmitterArray[j].def, em->r, em->g, em->b, em->a, em->endR, em->endG, em->endB, em->endA,
                                         em->size, em->endSize, em->gravity, em->lifeClass, em->behaviour, em->picture, 0);
                    ParticleEmitterArray[j].data = *em;
                    nmParticleEmitterRecs++;
                }
            }
        } else if (e->flags & 0x8000) {
            e->f04 = 0;
        }
    }
    if (w->segmentSize == 0.0f)
        w->segmentSize = 960.0f;
    if (w->mapTexture) {
        RELOCATE(_texture, w->mapTexture, w);
        textureInitTexture(w->mapTexture);
    }
    if (w->megatiled) {
        w->numDoors = 0;
        w->doors = 0;
        RELOCATE(MegatileRoot, w->megatiled, w);
        megatileInit(w->megatiled, w);
        _engineCheckStack("world.cc", 0x147);
        scePrintf("qmt1\n");
        megatileGenerate(w);
        scePrintf("qmt2\n");
        _engineCheckStack("world.cc", 0x14B);
    } else {
        texmapstart = w->firstPage;
        texmapend = w->lastPage;
        if (w->flags & 1) {
            texmapstart = texmapstart / 4;
            texmapend = texmapend / 4;
        }
        for (int i = 0; i < texmapend - texmapstart + 1; i++)
            texmap[i] = texmapstart + i;
    }
    if (w->tree && *w->tree == 0x4567)
        w->tree = w->tree + 1;
    map::earlyInit(w);
    if (!w->megatiled)
        return 0;
    return w->cellListBase;
}

// Loads the lumps of the entries flagged 0x800 and, for a level with a segment cache, sizes it:
// the cache holds the most 128 KB blocks the texture pages of any 3x3 area of the level's grid take together.
void worldAllocateSegments(_worldHeader *w)
{
    char name[0xA0];
    for (int i = 0; i < w->numEntries; i++) {
        if (w->entries[i].flags & 0x800) {
            sprintf(name, "%s.lmp", (char *)(WorldEntryData *)w->entries[i].data);
            lumpLoad(name);
        }
    }
    texLoadAlwaysLoadedPages();
    if (w->segmentBlocks && !w->segmentCache) {
        int most = 0;
        for (int y = 1; y < 99; y++) {
            for (int x = 1; x < 99; x++) {
                int sum = getSegmentBlocks(w, x - 1, y - 1) + getSegmentBlocks(w, x - 1, y) + getSegmentBlocks(w, x - 1, y + 1) +
                          getSegmentBlocks(w, x, y - 1) + getSegmentBlocks(w, x, y) + getSegmentBlocks(w, x, y + 1) +
                          getSegmentBlocks(w, x + 1, y - 1) + getSegmentBlocks(w, x + 1, y) + getSegmentBlocks(w, x + 1, y + 1);
                if (sum > most)
                    most = sum;
            }
        }
#ifdef FAYDARK_PC
        bool hostOn();                          // port/platform/host.cpp: seven by seven then (main/texprocessload.cpp)
        for (int y = 0; hostOn() && y < 94; y++) {
            for (int x = 0; x < 94; x++) {
                int sum = 0;
                for (int i = 0; i < 49; i++)
                    sum += getSegmentBlocks(w, x + i % 7, y + i / 7);
                if (sum > most)
                    most = sum;
            }
        }
        if (most > 254)                         // their numbers are bytes, and 255 ends a list
            most = 254;
#endif
        w->segmentBlocks = most;
        w->segmentCache = memAlloc(most << 17, "segment cache");
    }
}

// Frees what the world holds on to: the textures of its entries, the water patches' links, the megatile data.
void worldFreeWorld(_worldHeader *w)
{
    int i = 0;
    if (w->numEntries > 0) {
        do {
            WorldEntry *e = &w->entries[i];
            if (e->page != 0) {
                int slot = texturePageTable[e->page];
                if (slot != -1)
                    textureFreeTexture((_texture *)(texturePageLoc[slot] + e->textureOffset));
            }
            if (e->flags & 0x80) {
                WorldEntryData *d = e->data;
                if (d->patch) {
                    d->patch->owner = 0;
                    d->patch = 0;
                }
            }
            i++;
        } while (i < w->numEntries);
    }
    if (w->mapTexture)
        textureFreeTexture(w->mapTexture);
    if (w->segmentCache) {
        memFree(w->segmentCache);
        w->segmentCache = 0;
    }
    if (mt_dyndat) {
        memFree(mt_dyndat);
        mt_dyndat = 0;
    }
    if (mt_throwaway) {
        memFree(mt_throwaway);
        mt_throwaway = 0;
    }
    texClearAlwaysLoadedPages();
}

// The door nearest to the point (within 80 units) that has not been taken yet, which it takes; -1 when none. A door's
// position is turned by its angle (the other way round when its first entry is mirrored, bit 6) before measuring.
int worldFindClosestDoor(_worldHeader *w, Point3 pos)
{
    float best = 6400.0f;
    int found = -1;
    for (int i = 0; i < w->numDoors; i++) {
        WorldDoor *d = &w->doors[i];
        Point3 at;
        float c = d->cosine * 0.00003051851f;
        float s = d->sine * 0.00003051851f;
        Point3 *pa = &at;
        pa->x = d->x * 0.25f;
        at.y = d->y * 0.25f;
        at.z = d->z * 0.25f;
        Point3 r;
        if (w->entries[d->first].flags & 0x40) {
            r.x = at.x * c + at.y * s;
            r.y = at.x * s - at.y * c;
        } else {
            r.x = at.x * c - at.y * s;
            r.y = at.x * s + at.y * c;
        }
        r.z = at.z;
        float dx = pos.x - r.x;
        float dy = pos.y - r.y;
        float dz = pos.z - r.z;
        float dist = dx * dx + dy * dy + dz * dz;
        if (best < dist)
            continue;
        best = dist;
        found = i;
    }
    if (found < 0)
        return -1;
    if (w->doors[found].flags & 1)
        return -1;
    w->doors[found].flags |= 1;
    return found;
}

// Box around the entries of a door, pulled in by 48 units on every side; both corners are zero for a negative door.
void worldFindDoorBoundingBox(_worldHeader *w, int door, Point3 *outMin, Point3 *outMax)
{
    if (door < 0) {
        outMin->x = outMin->y = outMin->z = 0.0f;
        outMax->x = outMax->y = outMax->z = 0.0f;
        return;
    }
    Point3 min(1e+6f, 1e+6f, 1e+6f);
    Point3 max((-1e+6f), (-1e+6f), (-1e+6f));
    for (int i = 0; i < w->doors[door].count; i++) {
        WorldEntry *e = &w->entries[w->doors[door].first + i];
        if (e->minX < min.x)
            min.x = e->minX;
        if (e->minY < min.y)
            min.y = e->minY;
        if (e->minZ < min.z)
            min.z = e->minZ;
        if (max.x < e->maxX)
            max.x = e->maxX;
        if (max.y < e->maxY)
            max.y = e->maxY;
        if (max.z < e->maxZ)
            max.z = e->maxZ;
    }
    min.x += 48.0f;
    min.y += 48.0f;
    min.z += 48.0f;
    max.x -= 48.0f;
    max.y -= 48.0f;
    max.z -= 48.0f;
    *outMin = min;
    *outMax = max;
}

// Moves door `door` to `pos` turned by `heading`: each of its entries gets the rotated position (the other way round
// for a mirrored one, bit 6) and the door's angle turned by heading, both clamped to 16 bits.
void worldMoveDoor(_worldHeader *w, int door, Point3 pos, short heading)
{
    if (door < 0)
        return;
    pos *= 4.0f;
    float k = 32767.0f;
    float s = isin(heading);
    float c = icos(heading);
    float dc = w->doors[door].cosine;
    float ds = w->doors[door].sine;
    float rc = (c * dc * 0.00003051851f - s * ds * 0.00003051851f) * k;
    float rs = (s * dc * 0.00003051851f + c * ds * 0.00003051851f) * k;
    int ncos = (int)floorf(rc + 0.5f);
    int nsin = (int)floorf(rs + 0.5f);
    if (ncos > 0x7FFF)
        ncos = 0x7FFF;
    if (ncos < -0x8000)
        ncos = -0x8000;
    if (nsin > 0x7FFF)
        nsin = 0x7FFF;
    if (nsin < -0x8000)
        nsin = -0x8000;
    for (int i = 0; i < w->doors[door].count; i++) {
        WorldEntry *e = &w->entries[w->doors[door].first + i];
        float x = w->doors[door].x + pos.x;
        float y = w->doors[door].y + pos.y;
        float z = w->doors[door].z + pos.z;
        if (e->flags & 0x40) {
            e->doorX = (int)(x * c - y * s);
            e->doorY = (int)(x * s + y * c);
        } else {
            e->doorX = (int)(x * c + y * s);
            e->doorY = (int)(-x * s + y * c);
        }
        e->doorSin = nsin;
        e->doorCos = ncos;
        e->doorZ = (int)z;
    }
}

// The highest height of the polysets under a point (looked up in each polyset's own height grid, turned by its angle), 0 when there are none.
float worldFindPointHeight(_worldHeader *w, Point3 p)
{
    float k = 0.00625f;
    int gx = (int)floorf(p.x * k);
    int gy = (int)floorf(p.y * k);
    gx -= w->gridX;
    gy -= w->gridY;
    if (gx < 0 || gy < 0 || gx >= w->gridW || gy >= w->gridH)
        return 0.0f;
    int best = -1000000;
    short *list = w->gridCells[gy * w->gridW + gx];
    for (int i = 0; list[i] != -1; i++) {
        collisionPart *part = &w->polysets[list[i]];
        int flags = part->flags;
        if (flags & 2)
            continue;
        if (p.x < part->minX || p.y < part->minY || part->maxX < p.x || part->maxY < p.y)
            continue;
        HeightMap *map = part->map;
        Point3 d;
        Point3 r;
        setXY(d, p.x - part->posX, p.y - part->posY);
        float c = part->cosine * 0.00003051851f;
        float s = part->sine * 0.00003051851f;
        if (flags & 1) {
            r.x = d.x * c + d.y * s;
            r.y = d.x * s - d.y * c;
        } else {
            r.x = d.x * c + d.y * s;
            r.y = -d.x * s + d.y * c;
        }
        r.x *= 0.25f;
        r.y *= 0.25f;
        int hx = (int)floorf(r.x);
        int hy = (int)floorf(r.y);
        int x0 = map->x0;
        int y0 = map->y0;
        int width = map->width;
        int row = hy - y0;
        if (row < 0 || row > map->height - 1)
            continue;
        int col = hx - x0;
        if (col < 0 || col > width - 1)
            continue;
        int v = (map->samples[row * width + col] >> 4) + part->height;
        best = best < v ? v : best;
    }
    return best >= -100000 ? (float)best : 0.0f;
}

// Lists (ended by a null) in `out` up to max - 1 parts of the world that touch the box and have collision on, each
// once, going through the grid cells the box covers.
void makeCollisionList(_worldHeader *w, float minX, float minY, float maxX, float maxY, collisionPart **out, int max)
{
    float k = 0.00625f;
    int x0 = (int)floorf(minX * k);
    int y0 = (int)floorf(minY * k);
    int x1 = (int)floorf(maxX * k);
    int y1 = (int)floorf(maxY * k);
    x0 -= w->gridX;
    y0 -= w->gridY;
    x1 -= w->gridX;
    y1 -= w->gridY;
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > w->gridW - 1)
        x1 = w->gridW - 1;
    if (y1 > w->gridH - 1)
        y1 = w->gridH - 1;
    int n = 0;
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            short *list = w->gridCells[y * w->gridW + x];
            int i = 0;
            while (list[i] != -1) {
                collisionPart *p = &w->polysets[list[i++]];
                if (p->frame == collisionFrame || (p->flags & 2))
                    continue;
                if (maxX < p->minX || maxY < p->minY || p->maxX < minX || p->maxY < minY)
                    continue;
                p->frame = collisionFrame;
                out[n++] = p;
                if (n == max - 1) {
                    out[n++] = 0;
                    return;
                }
            }
        }
    }
    out[n++] = 0;
}

// The height of the highest floor within radius of pos that is at most 12 units above it (looked up in the height grids of the polysets near
// it), -1000000 when there is none.
float worldFindStandHeight(_worldHeader *w, Point3 pos, float radius)
{
    collisionPart *list[64];
    Point3 d;
    Point3 r;
    collisionFrame++;
    makeCollisionList(w, pos.x - radius, pos.y - radius, pos.x + radius, pos.y + radius, list, 64);
    radius *= 0.25f;
    int cells = (int)ceilf(radius);
    radius *= radius;
    int best = -1000000;
    for (int i = 0; list[i]; i++) {
        collisionPart *part = list[i];
        HeightMap *map = part->map;
        if (!(best < map->maxH + part->height))
            continue;
        if (pos.z + 12.0f < map->minH + part->height)
            continue;
        setXY(d, pos.x - part->posX, pos.y - part->posY);
        float c = part->cosine * 0.00003051851f;
        float s = part->sine * 0.00003051851f;
        int flags = part->flags;
        if (flags & 1) {
            r.x = d.x * c + d.y * s;
            r.y = d.x * s - d.y * c;
        } else {
            r.x = d.x * c + d.y * s;
            r.y = -d.x * s + d.y * c;
        }
        r.x *= 0.25f;
        r.y *= 0.25f;
        int hx = (int)floorf(r.x);
        int hy = (int)floorf(r.y);
        int x0 = map->x0;
        int y0 = map->y0;
        int width = map->width;
        int xmin = hx - cells;
        int xmax = hx + cells + 1;
        int ymin = hy - cells;
        int ymax = hy + cells + 1;
        for (int y = ymin; y <= ymax; y++) {
            int row = y - y0;
            if (row < 0 || row >= map->height)
                continue;
            for (int x = xmin; x <= xmax; x++) {
                int col = x - x0;
                if (col < 0 || col >= map->width)
                    continue;
                int h = (map->samples[row * width + col] >> 4) + part->height;
                if (!(best < h))
                    continue;
                if (pos.z + 12.0f < h)
                    continue;
                float dx = x - r.x;
                float dy = y - r.y;
                if (dx * dx + dy * dy < radius) {
                    best = h;
                    if (!(best < map->maxH + part->height))
                        goto nextPart;
                }
            }
        }
    nextPart:;
    }
    return best;
}

// Same as worldFindStandHeight without the 12-unit ceiling over pos.z and the lower bound of the height range: the highest floor near pos at
// all, -1000000 when there is none.
float worldFindHeight(_worldHeader *w, Point3 pos, float radius)
{
    collisionPart *list[64];
    Point3 d;
    Point3 r;
    collisionFrame++;
    makeCollisionList(w, pos.x - radius, pos.y - radius, pos.x + radius, pos.y + radius, list, 64);
    radius *= 0.25f;
    int cells = (int)ceilf(radius);
    radius *= radius;
    int best = -1000000;
    for (int i = 0; list[i]; i++) {
        collisionPart *part = list[i];
        HeightMap *map = part->map;
        if (!(best < map->maxH + part->height))
            continue;
        setXY(d, pos.x - part->posX, pos.y - part->posY);
        float c = part->cosine * 0.00003051851f;
        float s = part->sine * 0.00003051851f;
        int flags = part->flags;
        if (flags & 1) {
            r.x = d.x * c + d.y * s;
            r.y = d.x * s - d.y * c;
        } else {
            r.x = d.x * c + d.y * s;
            r.y = -d.x * s + d.y * c;
        }
        r.x *= 0.25f;
        r.y *= 0.25f;
        int hx = (int)floorf(r.x);
        int hy = (int)floorf(r.y);
        int x0 = map->x0;
        int y0 = map->y0;
        int width = map->width;
        int xmin = hx - cells;
        int xmax = hx + cells + 1;
        int ymin = hy - cells;
        int ymax = hy + cells + 1;
        for (int y = ymin; y <= ymax; y++) {
            int row = y - y0;
            if (row < 0 || row >= map->height)
                continue;
            for (int x = xmin; x <= xmax; x++) {
                int col = x - x0;
                if (col < 0 || col >= map->width)
                    continue;
                int h = (map->samples[row * width + col] >> 4) + part->height;
                if (!(best < h))
                    continue;
                float dx = x - r.x;
                float dy = y - r.y;
                if (dx * dx + dy * dy < radius) {
                    best = h;
                    if (!(best < map->maxH + part->height))
                        goto nextPart;
                }
            }
        }
    nextPart:;
    }
    return best;
}

// Whether a point of the height grids within radius of pos is flagged (bit 0 of its sample): 1.0 when there is one, else 0.
float worldTestForbidden(_worldHeader *w, Point3 pos, float radius)
{
    collisionPart *list[64];
    Point3 d;
    Point3 r;
    collisionFrame++;
    makeCollisionList(w, pos.x - radius, pos.y - radius, pos.x + radius, pos.y + radius, list, 64);
    radius *= 0.25f;
    int cells = (int)ceilf(radius);
    radius *= radius;
    int best = -1000000;
    for (int i = 0; list[i]; i++) {
        collisionPart *part = list[i];
        HeightMap *map = part->map;
        if (!(best < map->maxH + part->height))
            continue;
        setXY(d, pos.x - part->posX, pos.y - part->posY);
        float c = part->cosine * 0.00003051851f;
        float s = part->sine * 0.00003051851f;
        int flags = part->flags;
        if (flags & 1) {
            r.x = d.x * c + d.y * s;
            r.y = d.x * s - d.y * c;
        } else {
            r.x = d.x * c + d.y * s;
            r.y = -d.x * s + d.y * c;
        }
        r.x *= 0.25f;
        r.y *= 0.25f;
        int hx = (int)floorf(r.x);
        int hy = (int)floorf(r.y);
        int x0 = map->x0; int y0 = map->y0; int width = map->width;
        int xmin = hx - cells;
        int xmax = hx + cells + 1;
        int ymin = hy - cells;
        int ymax = hy + cells + 1;
        for (int y = ymin; y <= ymax; y++) {
            int row = y - y0;
            if (row < 0 || row >= map->height)
                continue;
            for (int x = xmin; x <= xmax; x++) {
                int col = x - x0;
                if (col < 0 || col >= map->width)
                    continue;
                short sample = map->samples[row * width + col];
                if (sample & 1) {
                    float dx = x - r.x;
                    float dy = y - r.y;
                    if (dx * dx + dy * dy < radius)
                        return 1.0f;
                }
            }
        }
    }
    return 0.0f;
}

static inline int toCell(float a, int b) { return (int)(a * (1.0f / 24.0f) - b + 0.5f); }

// A debug view of the route grid: around the point (3 cells each way) every cell shows, for each of its 8 neighbour directions whose bit is set
// in the cell, a 6-unit white line from the cell's corner (cells are 24 units, drawn 180 units up).
void worldDrawRouteData(_worldHeader *w, Point3 pos)
{
    int gy = toCell(pos.y, w->pathY);
    int gx = toCell(pos.x, w->pathX);
    for (int y = gy - 3; y <= gy + 3; y++) {
        int x = gx - 3;
        int x1 = gx + 3;
        for (; x <= x1; x++) {
            int bits = w->pathCells[y * w->pathWidth + x];
            float dirX[8] = {-1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, -1.0f, -1.0f};
            float dirY[8] = {-1.0f, -1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f};
            Point3 corner((x + w->pathX) * 24, (y + w->pathY) * 24, 180.0f);
            for (int b = 0; b < 8; b++) {
                if (!((bits >> b) & 1))
                    continue;
                Point3 to = corner + Point3(dirX[b], dirY[b], 0.0f) * 6.0f;
                P_Line(corner, to, 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            }
        }
    }
}

int worldCanPass(_worldHeader *w, Point3 from, Point3 to, float radius, int mask)
{
    int retry = 0;
    float stepLen = minF(24.0f, radius + radius);
    Point3 cur = from;
    Point3 way;
    setXYZ(way, to.x - from.x, to.y - from.y, 0.0f);
    float len = lengthXY(way);
    const Point3 &dir = way *= 1.0f / len;
    Point3 unit = dir;
    while (12.0f < len) {
        cur.z = worldFindStandHeight(w, cur, radius);
        float s = retry ? 3.0f : stepLen;
        Point3 move = dir * minF(len, s);
        float t = worldClipMotion(w, cur, move, radius, mask, 0);
        if (t < 1.0f) {
            if (retry)
                return 0;
            retry = 1;
        } else {
            if (retry) {
                retry++;
                if (retry > 20)
                    retry = 0;
            }
            len -= stepLen;
            cur += move;
        }
    }
    return 1;
}

float worldClipMotion(_worldHeader *w, Point3 from, Point3 delta, float radius, int mask, Point3 *normal)
{
    collisionPart *list[256];
    Point3 dir;
    struct {
        float t;                // how far it gets
        int pad04;
        Point2 at;              // the sample that stops it
    } hit;
    Point2 r;
    Point2 rdir;
    Point2 rel;
    Point3 p;
    collisionFrame++;
    float toX = from.x + delta.x;
    float toY = from.y + delta.y;
    makeCollisionList(w, minF(from.x, toX) - radius, minF(from.y, toY) - radius, maxF(from.x, toX) + radius, maxF(from.y, toY) + radius,
                      list, 256);
    delta.x *= 0.25f;
    radius *= 0.25f;
    float r2 = radius * radius;
    delta.y *= 0.25f;
    float len = sqrtf(delta.x * delta.x + delta.y * delta.y);
    float inv = 1.0f / len;
    dir.x = delta.x * inv;
    dir.y = delta.y * inv;
    dir.z = delta.z * inv;
    int cells = (int)ceilf(radius);
    int zlo = (int)floorf(minF(from.z, from.z + delta.z));
    hit.t = len;
    for (int i = 0; list[i]; i++) {
        collisionPart *part = list[i];
        HeightMap *map = part->map;
        int flags = part->flags;
        if (!(flags & 4) && map->maxH + part->height < zlo + 12)
            continue;
        setXY(rel, from.x - part->posX, from.y - part->posY);
        float c = part->cosine * 0.00003051851f;
        float s = part->sine * 0.00003051851f;
        if (flags & 1) {
            r.x = rel.x * c + rel.y * s;
            r.y = rel.x * s - rel.y * c;
            rdir.x = dir.x * c + dir.y * s;
            rdir.y = dir.x * s - dir.y * c;
        } else {
            r.x = rel.x * c + rel.y * s;
            r.y = -rel.x * s + rel.y * c;
            rdir.x = dir.x * c + dir.y * s;
            rdir.y = -dir.x * s + dir.y * c;
        }
        r.x *= 0.25f;
        r.y *= 0.25f;
        int hx = (int)floorf(r.x);
        int hy = (int)floorf(r.y);
        int ex = (int)floorf(r.x + rdir.x * len);
        int ey = (int)floorf(r.y + rdir.y * len);
        int xmin = (hx < ex ? hx : ex) - cells;
        int xmax = (ex < hx ? hx : ex) + cells + 1;
        int ymin = (hy < ey ? hy : ey) - cells;
        int ymax = (ey < hy ? hy : ey) + cells + 1;
        int x0 = map->x0;
        int y0 = map->y0;
        int width = map->width;
        for (int y = ymin; y <= ymax; y++) {
            int row = y - y0;
            if (row < 0 || row >= map->height)
                continue;
            for (int x = xmin; x <= xmax; x++) {
                int col = x - x0;
                if (col < 0 || col >= map->width)
                    continue;
                int h = map->samples[row * width + col];
                if (h & mask)
                    h = 0x7D00;
                else
                    h = (h >> 4) + part->height;
                if (h < zlo + 12)
                    continue;
                float dx = x - r.x;
                float dy = y - r.y;
                float cross = dx * rdir.y - dy * rdir.x;
                if (radius + 0.01f < fabsf(cross))
                    continue;
                float along = dx * rdir.x + dy * rdir.y;
                if (along < 0.0f)
                    continue;
                if ((float)h < from.z + along * dir.z + 12.0f)
                    continue;
                float chord = r2 - cross * cross;
                float back;
                if (chord > 0.0f)
                    back = sqrtf(chord);
                else
                    back = 0.0f;
                float t = along - back;
                if (t < hit.t) {
                    hit.t = t;
                    int mirrored = part->flags;
                    int tx = x * 4;
                    int ty = y * 4;
                    if (mirrored & 1) {
                        hit.at.x = tx * c + ty * s + part->posX;
                        hit.at.y = tx * s - ty * c + part->posY;
                    } else {
                        hit.at.x = tx * c - ty * s + part->posX;
                        hit.at.y = tx * s + ty * c + part->posY;
                    }
                }
            }
        }
    }
    if (len <= hit.t)
        return 1.0f;
    if (normal) {
        normal->z = 0.0f;
        p = from + dir * hit.t;
        float nx = p.x - hit.at.x;
        float ny = p.y - hit.at.y;
        float il = 1.0f / sqrtf(nx * nx + ny * ny);
        normal->x = nx * il;
        normal->y = ny * il;
    }
    return hit.t * inv;
}

// Sets the view volumes: fov (degrees) gives the screen distance and, with the aspect factors, the side planes of the view
// frustum (extended by one degree) and of the clip frustum (clipFov).
void worldSetFrustum(float fov, float aspectX, float clipFov, float aspectY)
{
    float k = 0.017453291f;
    worldScrz = 477.5f / tanf(fov * k * 0.5f);
    float t = tanf((fov + 1.0f) * k * 0.5f);
    viewFrustum[2].x = 0.0f;
    viewFrustum[2].y = 1.0f;
    viewFrustum[2].z = t * aspectY;
    viewFrustum[3].x = 0.0f;
    viewFrustum[3].y = -1.0f;
    viewFrustum[3].z = t * aspectY;
    viewFrustum[0].x = 1.0f;
    viewFrustum[0].y = 0.0f;
    viewFrustum[0].z = t * aspectX;
    viewFrustum[1].x = -1.0f;
    viewFrustum[1].y = 0.0f;
    viewFrustum[1].z = t * aspectX;
    viewFrustum[4].x = 0.0f;
    viewFrustum[4].y = 0.0f;
    viewFrustum[4].z = -1.0f;
    viewFrustum[5].x = 0.0f;
    viewFrustum[5].y = 0.0f;
    viewFrustum[5].z = 1.0f;
    for (int n = 0; n < 6; n++) {
        float inv = 1.0f / sqrtf(viewFrustum[n].x * viewFrustum[n].x + viewFrustum[n].y * viewFrustum[n].y + viewFrustum[n].z * viewFrustum[n].z);
        viewFrustum[n] *= inv;
    }
    float t2 = tanf(clipFov * 0.017453291f * 0.5f);
    clipViewFrustum[2].x = 0.0f;
    clipViewFrustum[2].y = 1.0f;
    clipViewFrustum[2].z = t2;
    clipViewFrustum[3].x = 0.0f;
    clipViewFrustum[3].y = -1.0f;
    clipViewFrustum[3].z = t2;
    clipViewFrustum[0].x = 1.0f;
    clipViewFrustum[0].y = 0.0f;
    clipViewFrustum[0].z = t2 * aspectX;
    clipViewFrustum[1].x = -1.0f;
    clipViewFrustum[1].y = 0.0f;
    clipViewFrustum[1].z = t2 * aspectX;
    clipViewFrustum[4].x = 0.0f;
    clipViewFrustum[4].y = 0.0f;
    clipViewFrustum[4].z = -1.0f;
    clipViewFrustum[5].x = 0.0f;
    clipViewFrustum[5].y = 0.0f;
    clipViewFrustum[5].z = 1.0f;
    for (int n = 0; n < 6; n++) {
        float inv = 1.0f / sqrtf(clipViewFrustum[n].x * clipViewFrustum[n].x + clipViewFrustum[n].y * clipViewFrustum[n].y + clipViewFrustum[n].z * clipViewFrustum[n].z);
        clipViewFrustum[n] *= inv;
    }
}

// Turns the view and clip frustums (side planes in camera space) into world space planes for the camera matrix: each plane's
// normal is rotated, its distance is taken from the camera's position, and the far planes are pushed out to farClip and the
// near plane back by 18. frustumNormalSign (and the clip one) record which sign each normal component has. In the half
// frustum modes (1 and 3: no left plane, 2 and 3: no right plane) the side normals are made straight ahead for the
// transform and put back afterwards.
void worldTransformFrustum(Matrix34 *cam)
{
    Point3 o;
    Point3 d = Point3(-cam->m[9], -cam->m[10], -cam->m[11]);
    o.x = d.x * cam->m[0] + d.y * cam->m[1] + d.z * cam->m[2];
    o.y = d.x * cam->m[3] + d.y * cam->m[4] + d.z * cam->m[5];
    o.z = d.x * cam->m[6] + d.y * cam->m[7] + d.z * cam->m[8];
    int i;
    Point3 *vf = viewFrustum;
    Point3 saved0 = vf[0];
    Point3 saved1 = vf[1];
#ifdef FAYDARK_PC
    extern float host_wide;             // port/platform/host.cpp
    if (host_wide > 1.0f) {
        for (i = 0; i < 2; i++) {
            vf[i].z *= host_wide;
            vf[i] *= 1.0f / sqrtf(vf[i].x * vf[i].x + vf[i].z * vf[i].z);
        }
    }
#endif
    if (halfFrustumMode != 0) {
        if (halfFrustumMode == 1 || halfFrustumMode == 3) {
            vf[0].x = 1.0f;
            vf[0].y = 0.0f;
            vf[0].z = 0.0f;
        }
        if ((unsigned char)(halfFrustumMode - 2) < 2) {
            vf[1].x = -1.0f;
            vf[1].y = 0.0f;
            vf[1].z = 0.0f;
        }
    }
    for (i = 0; i < 6; i++) {
        worldFrustum[i].normal.x = vf[i].x * cam->m[0] + vf[i].y * cam->m[1] + vf[i].z * cam->m[2];
        worldFrustum[i].normal.y = vf[i].x * cam->m[3] + vf[i].y * cam->m[4] + vf[i].z * cam->m[5];
        worldFrustum[i].normal.z = vf[i].x * cam->m[6] + vf[i].y * cam->m[7] + vf[i].z * cam->m[8];
        worldFrustum[i].distance = -planeDot(worldFrustum[i], o);
    }
    vf[0] = saved0;
    vf[1] = saved1;
    worldFrustum[4].distance += farClip;
    worldFrustum[5].distance -= 18.0f;
    for (i = 0; i < 6; i++) {
        frustumNormalSign[i][0] = worldFrustum[i].normal.x > 0.0f;
        frustumNormalSign[i][1] = worldFrustum[i].normal.y > 0.0f;
        frustumNormalSign[i][2] = worldFrustum[i].normal.z > 0.0f;
    }
    Point3 *cv = clipViewFrustum;
    for (i = 0; i < 6; i++) {
        worldClipFrustum[i].normal.x = cv[i].x * cam->m[0] + cv[i].y * cam->m[1] + cv[i].z * cam->m[2];
        worldClipFrustum[i].normal.y = cv[i].x * cam->m[3] + cv[i].y * cam->m[4] + cv[i].z * cam->m[5];
        worldClipFrustum[i].normal.z = cv[i].x * cam->m[6] + cv[i].y * cam->m[7] + cv[i].z * cam->m[8];
        worldClipFrustum[i].distance = -planeDot(worldClipFrustum[i], o);
    }
    worldClipFrustum[4].distance += farClip;
    worldClipFrustum[5].distance -= 18.0f;
    for (i = 0; i < 6; i++) {
        clipFrustumNormalSign[i][0] = worldClipFrustum[i].normal.x > 0.0f;
        clipFrustumNormalSign[i][1] = worldClipFrustum[i].normal.y > 0.0f;
        clipFrustumNormalSign[i][2] = worldClipFrustum[i].normal.z > 0.0f;
    }
}

// Tests the box (min and max per axis) against the planes whose bit is clear in mask: 0 when it is outside one of them,
// else mask with the bits set of the planes the box is completely inside.
int worldClipCubeToFrustum(float (*box)[2], int mask)
{
    signed char *base = &frustumNormalSign[0][0];
    signed char *s = base + 2;
    FrustumPlane *pl = worldFrustum;
    for (int i = 0; i < 6; i++, s += 3, pl++) {
        if ((mask >> i) & 1)
            continue;
        float pd = pl->distance;
        float d = pd;
        d += pl->normal.x * box[0][s[-2]];
        d += pl->normal.y * box[1][s[-1]];
        d += pl->normal.z * box[2][s[0]];
        float e = pd;
        e += pl->normal.x * box[0][s[-2] ^ 1];
        e += pl->normal.y * box[1][s[-1] ^ 1];
        e += pl->normal.z * box[2][s[0] ^ 1];
        if (d < 0.0f)
            return 0;
        if (e >= 0.0f)
            mask |= 1 << i;
    }
    return mask;
}

// Sets the bits of mask for the clip frustum planes (whose bit is clear) that the box is completely inside.
int worldClipCubeToClipFrustum(float (*box)[2], int mask)
{
    for (int i = 0; i < 6; i++) {
        if ((mask >> i) & 1)
            continue;
        float e = worldClipFrustum[i].distance;
        e += worldClipFrustum[i].normal.x * box[0][clipFrustumNormalSign[i][0] ^ 1];
        e += worldClipFrustum[i].normal.y * box[1][clipFrustumNormalSign[i][1] ^ 1];
        e += worldClipFrustum[i].normal.z * box[2][clipFrustumNormalSign[i][2] ^ 1];
        if (e >= 0.0f)
            mask |= 1 << i;
    }
    return mask;
}

// 1 when the box is on the inner side of every plane of the frustum, else 0.
int worldClipCubeToFrustumOnce(float (*box)[2])
{
    Packet other;           // retail keeps 16 bytes of stack for something it never touches (0x1780e8, 0x178180)
    signed char *base = &frustumNormalSign[0][0];
    signed char *s = base + 2;
    FrustumPlane *pl = worldFrustum;
    for (int i = 0; i < 6; i++) {
        float d = pl->distance + pl->normal.x * box[0][s[-2]] + pl->normal.y * box[1][s[-1]] + pl->normal.z * box[2][s[0]];
        pl++;
        s += 3;
        if (d < 0.0f)
            return 0;
    }
    return 1;
}

// A VIF code that unpacks `num` rows of the given format to `address`.
static inline void putUnpack(Packet &p, int address, int format, int num)
{
    unsigned code = 0x60000000 | address;
    code |= (format << 24) | (num << 16);
    p.put(code);
}

// Clears the pool, links the patches into a list and sets up each patch's grid of packet tags.
void waterInit()
{
    memset(waterPatch, 0, nmWaterPatches * sizeof(WaterPatch));
    waterList = waterPatch;
    waterPatch[0].next = &waterPatch[1];
    int i;
    for (i = 1; i < nmWaterPatches - 1; i++) {
        waterPatch[i].next = &waterPatch[i + 1];
        waterPatch[i].prev = &waterPatch[i - 1];
    }
    waterPatch[i].prev = &waterPatch[i - 1];
    waterListBack = &waterPatch[i];
    for (i = 0; i < nmWaterPatches; i++)
        waterPatch[i].f1294 = 0xFFFE7960;
    Packet p;
    for (i = 0; i < nmWaterPatches; i++) {
        for (int j = 0; j < 33; j++) {
            p.cur = (unsigned *)&waterPatch[i].tile[j];
            if (j == 0)
                p.put(0);
            else
                p.put(0x14000038);
            p.put(0);
            if (j == 32) {
                p.put(0);
                p.put(0);
            } else {
                int address = ((j + 1) % 3) * 0x12C;
                p.put(address | 0x04000000);
                putUnpack(p, address, 1, 32);
            }
        }
    }
}

// Runs the water: patches nobody asked for in 200 frames are given back; a random raindrop bump
// is added now and then (every random number of frames) to every patch, each patch takes one step, and the edges of
// neighbouring patches are made to meet (heights and speeds of the border rows are copied both ways).
void worldRunWater(_worldHeader *w)
{
    if (gameIsPaused())
        return;
    for (int i = 0; i < nmWaterPatches; i++) {
        if (!waterPatch[i].owner)
            continue;
        if (frameNm - waterPatch[i].f1294 >= 200) {
            waterPatch[i].owner->data->patch = 0;
            waterPatch[i].owner = 0;
            continue;
        }
        if (worldWaterRainTimer-- < 0) {
            float r = worldWaterBumpRadius;
            float amount = worldWaterBumpAmount;
            float rr = r * r;
            float falloff = amount / rr;
            eRandState = eRandState * 0x19660D + 0x3C6EF35F;
            int cx = (eRandState >> 16) % 20 + 6;
            eRandState = eRandState * 0x19660D + 0x3C6EF35F;
            int cy = (eRandState >> 16) % 20 + 6;
            eRandState = eRandState * 0x19660D + 0x3C6EF35F;
            worldWaterRainTimer = (int)(eRandState >> 16) % worldWaterBumpTimer;
            int x0 = (int)(cx - r);
            int x1 = (int)(cx + r + 1.0f);
            int y0 = (int)(cy - r);
            int y1 = (int)(cy + r + 1.0f);
            if (x0 < 0)
                x0 = 0;
            if (x1 > 31)
                x1 = 31;
            if (y0 < 0)
                y0 = 0;
            if (y1 > 31)
                y1 = 31;
            for (int y = y0; y <= y1; y++) {
                for (int x = x0; x <= x1; x++) {
                    float d = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                    if (rr < d)
                        continue;
                    int v = (int)(amount - d * falloff) + waterPatch[i].velocity[y][x];
                    if (v > 0x7FFF)
                        v = 0x7FFF;
                    waterPatch[i].velocity[y][x] = v;
                }
            }
        }
        WorldEntryData *data = waterPatch[i].owner->data;
        waterStep(waterPatch[i].tile[0].height, waterPatch[i].velocity[0], data->waterBits);
    }
    for (int i = 0; i < nmWaterPatches; i++) {
        if (!waterPatch[i].owner)
            continue;
        WaterPolysetData *d = (WaterPolysetData *)(WorldEntryData *)waterPatch[i].owner->data;
        if (d->left != -1) {
            WorldEntry *e = &waterPatch[i].world->entries[d->left];
            WaterPatch *n = e->data->patch;
            if (n) {
                short *mine = waterPatch[i].tile[0].height;
                short *his = n->tile[0].height;
                for (int k = 0; k < 32; k++)
                    mine[k * 40] = his[k * 40 + 30];
                for (int k = 0; k < 32; k++)
                    his[k * 40 + 31] = mine[k * 40 + 1];
                short *mineV = waterPatch[i].velocity[0];
                short *hisV = n->velocity[0];
                for (int k = 0; k < 32; k++)
                    mineV[k * 32] = hisV[k * 32 + 30];
                for (int k = 0; k < 32; k++)
                    hisV[k * 32 + 31] = mineV[k * 32 + 1];
            }
        }
        if (d->up != -1) {
            WorldEntry *e = &waterPatch[i].world->entries[d->up];
            WaterPatch *n = e->data->patch;
            if (n) {
                short *mine = waterPatch[i].tile[0].height;
                short *his = n->tile[0].height;
                for (int k = 0; k < 32; k++)
                    mine[k] = his[30 * 40 + k];
                for (int k = 0; k < 32; k++)
                    his[31 * 40 + k] = mine[40 + k];
                short *mineV = waterPatch[i].velocity[0];
                short *hisV = n->velocity[0];
                for (int k = 0; k < 32; k++)
                    mineV[k] = hisV[30 * 32 + k];
                for (int k = 0; k < 32; k++)
                    hisV[31 * 32 + k] = mineV[32 + k];
            }
        }
    }
}

// The height of a point of a water patch.
static inline short heightAt(WaterPatch *p, int y, int x) { return p->tile[y].height[x]; }

// Resets the water of a patch: every point takes the average of its own old height and of the neighbouring patches' edge
// heights that are within 10 points of it (weighted by how close they are), and its speed is cleared.
void smoothPatch(_worldHeader *w, WaterPolysetData *ps)
{
    WaterPatch *left = 0;
    if (ps->left != -1) {
        WorldEntry *e = &w->entries[ps->left];
        left = e->data->patch;
    }
    WaterPatch *right = 0;
    if (ps->right != -1) {
        WorldEntry *e = &w->entries[ps->right];
        right = e->data->patch;
    }
    WaterPatch *prev = 0;
    if (ps->up != -1) {
        WorldEntry *e = &w->entries[ps->up];
        prev = e->data->patch;
    }
    WaterPatch *next = 0;
    if (ps->down != -1) {
        WorldEntry *e = &w->entries[ps->down];
        next = e->data->patch;
    }
    WaterPatch *p = ps->patch;
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            float sum = 0.0f;
            float weight = 0.0f;
            if (x < 10 && left) {
                float k = (10 - x) * 0.1f;
                sum = heightAt(left, y, 31) * k;
                weight = k;
            }
            if (y < 10 && prev) {
                float k = (10 - y) * 0.1f;
                float v = prev->tile[31].height[x] * k;
                weight += k;
                sum += v;
            }
            if (x >= 22 && right) {
                float k = (x - 21) * 0.1f;
                float v = heightAt(right, y, 0) * k;
                weight += k;
                sum += v;
            }
            if (y >= 22 && next) {
                float k = (y - 21) * 0.1f;
                float v = next->tile[0].height[x] * k;
                weight += k;
                sum += v;
            }
            if (weight < 1.0f)
                weight = 1.0f;
            p->velocity[y][x] = 0;
            p->tile[y].height[x] = (int)(sum / weight);
        }
    }
}

// Draws the water patch of a water polyset: the patch is taken from
// the back of the patch list when the polyset has none (and smoothed), or moved to the front when it has one; then a
// packet is built at glistp (a GIF block with the alpha and colour of the water, then the view matrix of the patch, then a
// REF tag to the patch's height rows) and queued with drawAddToList. In levels with flag 0x10 a raindrop splash and a
// droplet are now and then added on the polyset (1 time in 300 frames).
void drawWaterPatch(_worldHeader *w, PolysetHeader *ps, int priority)
{
    WaterPolysetData *data = (WaterPolysetData *)(ParticleEmitterData *)ps->emitter;
    if (!data->patch) {
        WaterPatch *p = waterListBack;
        waterListBack = p->prev;
        waterListBack->next = 0;
        if (p->owner)
            p->owner->data->patch = 0;
        p->next = waterList;
        p->owner = (WorldEntry *)ps;
        waterList->prev = p;
        waterList = p;
        p->prev = 0;
        p->f1294 = frameNm;
        p->world = w;
        data->patch = p;
        smoothPatch(w, data);
    } else {
        WaterPatch *p = data->patch;
        p->f1294 = frameNm;
        if (p->prev) {
            if (p->next)
                p->next->prev = p->prev;
            else
                waterListBack = p->prev;
            p->prev->next = p->next;
            p->next = waterList;
            waterList->prev = p;
            waterList = p;
            p->prev = 0;
        }
    }
    WaterPatch *patch = data->patch;
    Packet pk(glistp);
    int alt = ps->lightFlags & 0x1000;
    pk.openDma();
    pk.alignDirect();
    pk.openDirect();
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    pk.setTest(1, 0, 0, 1, 0, 0, 1, 3);
    int alpha = alt ? worldWaterAlpha2 : worldWaterAlpha;
    if (alpha < 0)
        pk.setReg(GS_ALPHA, ((long)-alpha << 32) | 0x68);
    else
        pk.setReg(GS_ALPHA, ((long)alpha << 32) | 0x64);
    pk.setReg(GS_TEX1, 0x61);
    int color = alt ? worldWaterColor2 : worldWaterColor;
    pk.setReg(GS_RGBAQ, color);
    pk.closeGif();
    pk.closeDirect();
    pk.put(priority | 0x04000000);
    pk.put(0x6C054000);
    float width = floorf(ps->box.max.x - ps->box.min.x + 0.5f);
    Matrix44 view;
    Matrix34 place;
    Matrix34 flat;
    memset(&flat, 0, sizeof flat);
    flat.m[2] = alt ? worldWaterWavyness2 : worldWaterWavyness;
    flat.m[4] = 1.0f;
    flat.m[6] = 1.0f;
    place = flat;
    place.m[9] = floorf(ps->box.min.x + 0.5f);
    place.m[10] = floorf(ps->box.min.y + 0.5f);
    place.m[11] = ps->z4 * 0.25f;
    matMul(&view, &place, (Matrix44 *)worldCharViewMatrix);
    pk.putMatrix((float *)&view);
    union {
        float f;
        int i;
    } scale;
    scale.f = width * 0.033333332f;
    pk.put(0x803E);
    pk.put(0x20AE4000);
    unsigned long tex = ((long)scale.i << 32) | 0x43;
    pk.put(tex);
    pk.put(tex >> 32);
    pk.put(0x14000036);
    pk.align();
    pk.closeCnt();
    pk.ref((char *)patch + 0x40, 0xA1);
    pk.endDma();
    unsigned long long *list = glistp;
    glistp = (unsigned long long *)pk.end();
    drawAddToList(list, 3, waterTexture, 0, 0);
    if ((levelFlags & 0x10) && !gameIsPaused()) {
        if (rand16() % 300 == 0) {
            Point3 at(ps->box.min.x, ps->box.min.y, ps->box.min.z);
            Point3 hi(ps->box.max.x, ps->box.max.y, ps->box.max.z);
            at += (hi - at) * (rand16() * (1.0f / 65536.0f));
            at.z = ps->box.min.z;
            worldPerturbWater(w, at, 1.5e+3f, 6.0f);
            Point3 vel(0.0f, 0.0f, 0.0f);
            at.z = worldFindHeight(w, at, 6.0f);
            P_AddParticle(&rainSplashParticle, &at, &vel, 0.0f);
            at.z = at.z + rand16() * (1.0f / 65536.0f) * 80.0f + 24.0f;
            P_AddParticle(&droplet, &at, &vel, 0.0f);
        }
    }
}

// Walks the world's tree of boxes and collects (up to maxFound - 1, then a 0) the water entries whose box touches the
// box min..max. A tree node is a halfword header: bit 15 set = split node (bit 14 = it has children, the low 12 bits the
// axis), otherwise a leaf with that many entry numbers after it.
void worldFindWaterPatches(_worldHeader *w, Point3 min, Point3 max, PolysetHeader **found, int maxFound)
{
    short *stack[16];
    int sp = 1;
    *found = 0;
    stack[0] = w->tree;
    while (sp > 0) {
        short *n = stack[--sp];
        short h = *n;
        if (h & 0x8000) {
            int axis = *(unsigned short *)n & 0xFFF;
            n++;
            if (h & 0x4000) {
                int lo = n[0] | n[1] << 16;
                n += 2;
                int hi = n[0] | n[1] << 16;
                n += 6;
                if ((&min.x)[axis] <= lo << 2)
                    stack[sp++] = n + 1;
                if (hi << 2 <= (&max.x)[axis])
                    stack[sp++] = n + *n;
            }
        } else {
            n++;
            for (int k = h; k != 0; k--) {
                WorldEntry *e = &w->entries[*(unsigned short *)n++];
                if (!(e->flags & 0x80))
                    continue;
                if (e->minX > max.x)
                    continue;
                if (e->maxX < min.x)
                    continue;
                if (e->minY > max.y)
                    continue;
                if (e->maxY < min.y)
                    continue;
                if (e->minZ > max.z)
                    continue;
                if (e->maxZ < min.z)
                    continue;
                *(WorldEntry **)found++ = e;        // one struct with two names in our headers: retail reads w->entries again after this store
                if (--maxFound == 1)
                    goto done;
            }
        }
    }
done:
    *found = 0;
}

// Pushes the water near pos down by `amount` with a falloff to radius (a splash): every water patch in reach has its speed
// grid raised by amount - amount * dist^2 / radius^2 at the points inside the circle (kept below 0x7FFF). Returns the
// number of patches found, or 0 during a cutscene skip.
int worldPerturbWater(_worldHeader *w, Point3 pos, float amount, float radius)
{
    PolysetHeader *found[16];
    if (cutSkipMode)
        return 0;
    Point3 min(pos.x - radius, pos.y - radius, pos.z - 1.0f);
    Point3 max(pos.x + radius, pos.y + radius, pos.z + 60.0f);
    worldFindWaterPatches(w, min, max, found, 16);
    int count = 0;
    for (; found[count]; count++) {
        WorldEntry *e = (WorldEntry *)found[count];
        WaterPatch *patch = e->data->patch;
        if (!patch)
            continue;
        float r = radius * 32.0f;
        float width = e->maxX - e->minX;        // in whole steps of 12
        width = (int)(width * 0.08333333f + 0.5f) * 12.0f;
        float scale = 1.0f / width;
        Point3 g;                               // where pos lies in the grid of 32 by 32
        setXYZ(g, pos.y - e->doorY * 0.25f, pos.x - e->doorX * 0.25f, pos.z - e->doorZ * 0.25f);
        g.y = g.y * 32.0f * scale + 16.0f;
        g.x = g.x * 32.0f * scale + 16.0f;
        float gridRadius = r * scale;
        int x0 = (int)(g.y - radius - 1.0f);
        int x1 = (int)(g.y + radius + 1.0f);
        int y0 = (int)(g.x - radius - 1.0f);
        int y1 = (int)(g.x + radius + 1.0f);
        if (x0 < 0)
            x0 = 0;
        if (x1 > 31)
            x1 = 31;
        if (y0 < 0)
            y0 = 0;
        if (y1 > 31)
            y1 = 31;
        float r2 = gridRadius * gridRadius;
        float falloff = amount / r2;
        for (int i = x0; i <= x1; i++) {
            for (int j = y0; j <= y1; j++) {
                float dx = i - g.y;
                float dy = j - g.x;
                float d = dy * dy + dx * dx;
                if (r2 < d)
                    continue;
                int v = (int)(amount - d * falloff) + patch->velocity[i][j];
                if (v > 0x7FFF)
                    v = 0x7FFF;
                patch->velocity[i][j] = v;
            }
        }
    }
    return count;
}

// Same walk as worldPrecacheWorld, but a visible entry is drawn (drawWorldPolyset, with a flag
// when it still crosses the clip frustum) while the display list has room; with drawing off it only asks for its texture.
// First the world's animated textures advance (not while paused). Gives up when less than 3000 words of display list are left.
void worldDrawWorld(_worldHeader *w)
{
    worldLastDrawSucceded = 1;
    if (!w)
        return;
    if (!gameIsPaused()) {
        Packet other;
        for (int i = 0; i < 64; i++) {
            WorldAnim *a = &worldAnimation[i];
            if (!a->state.count)
                break;
            Point3 v(0.0f, 0.0f, 0.0f);
            animAdvanceAnimationTime(&a->state, 1.0f, &v, 0, 0);
        }
    }
    PrecacheNode stack[16];
    int sp = 1;
    stack[0].node = w->tree;
    stack[0].mask = 0x8000;
    stack[0].box[0][0] = -1000000.0f;
    stack[0].box[0][1] = 1000000.0f;
    stack[0].box[1][0] = -1000000.0f;
    stack[0].box[1][1] = 1000000.0f;
    stack[0].box[2][0] = -60.0f;
    stack[0].box[2][1] = 780.0f;
    while (sp > 0) {
        sp--;
        short *n = stack[sp].node;
        short h = *n;
        if (h & 0x8000) {
            int axis = *(unsigned short *)n & 0xFFF;
            n++;
            int mask = stack[sp].mask;
            int hi = n[0] | n[1] << 16;
            n += 2;
            int lo = n[0] | n[1] << 16;
            n += 2;
            if (mask == 0x803F) {
                n += 4;
                stack[sp].node = n + 1;
                sp++;
                stack[sp].mask = 0x803F;
                stack[sp].node = n + *n;
                sp++;
            } else {
                float planeHi = hi << 2;
                int zlo = n[0] | n[1] << 16;
                n += 2;
                int zhi = n[0] | n[1] << 16;
                n += 2;
                stack[sp].box[2][0] = zlo << 2;
                stack[sp].box[2][1] = zhi << 2;
                float old = stack[sp].box[axis][1];
                stack[sp].box[axis][1] = planeHi;
                int low = worldClipCubeToFrustum(stack[sp].box, mask);
                stack[sp].box[axis][1] = old;
                old = stack[sp].box[axis][0];
                stack[sp].box[axis][0] = lo << 2;
                int high = worldClipCubeToFrustum(stack[sp].box, mask);
                if (low) {
                    if (high) {
                        stack[sp + 1] = stack[sp];
                        stack[sp].box[axis][0] = old;
                        stack[sp].box[axis][1] = planeHi;
                        stack[sp].mask = low;
                        stack[sp].node = n + 1;
                        sp++;
                        stack[sp].mask = high;
                        stack[sp].node = n + *n;
                        sp++;
                    } else {
                        stack[sp].box[axis][0] = old;
                        stack[sp].box[axis][1] = planeHi;
                        stack[sp].mask = low;
                        stack[sp].node = n + 1;
                        sp++;
                    }
                } else if (high) {
                    stack[sp].mask = high;
                    stack[sp].node = n + *n;
                    sp++;
                }
            }
        } else {
            n++;
            int mask = stack[sp].mask;
            for (int k = h; k != 0; k--) {
                WorldEntry *e = &w->entries[*(unsigned short *)n++];
                int clip = 0;
                if (mask != 0x803F) {
                    float box[3][2] = {{e->minX, e->maxX}, {e->minY, e->maxY}, {e->minZ, e->maxZ}};
                    int inside = worldClipCubeToFrustum(box, mask);
                    if (!inside)
                        continue;
                    clip = worldClipCubeToClipFrustum(box, inside) != 0x803F;
                }
                if (!worldDrawEnable) {
                    if (e->flags & 0xC880)
                        continue;
                    if (e->page != 0) {
                        int slot = texturePageTable[e->page];
                        if (slot == -1) {
                            worldLastDrawSucceded = 0;
                        } else {
                            _texture *tex = (_texture *)(texturePageLoc[slot] + e->textureOffset);
                            if (tex && (tex->flags & 0x100) && tex->data == 0) {
                                worldLastDrawSucceded = 0;
                                texCacheData(tex, e->page);
                            }
                        }
                    }
                } else {
                    if (GLISTSIZE - (glistp - gstart) < 3000)
                        return;
                    drawWorldPolyset(w, (PolysetHeader *)e, clip);
                }
            }
        }
    }
    modelClippingOn = 0;
}

// Walks the tree of boxes of the world against the frustum of cam and asks the texture cache for
// the page of every visible entry that is not loaded yet; a page that is not even on the level's list marks the last draw
// as failed. Nodes: see worldFindWaterPatches; the 0x803F mask means "inside every plane", which needs no more clipping.
void worldPrecacheWorld(_worldHeader *w, Matrix34 *cam)
{
    if (!w)
        return;
    worldTransformFrustum(cam);
    PrecacheNode stack[16];
    int sp = 1;
    stack[0].node = w->tree;
    stack[0].mask = 0x8000;
    stack[0].box[0][0] = -100000.0f;
    stack[0].box[0][1] = 100000.0f;
    stack[0].box[1][0] = -100000.0f;
    stack[0].box[1][1] = 100000.0f;
    stack[0].box[2][0] = -60.0f;
    stack[0].box[2][1] = 780.0f;
    while (sp > 0) {
        sp--;
        short *n = stack[sp].node;
        short h = *n;
        if (h & 0x8000) {
            int axis = *(unsigned short *)n & 0xFFF;
            n++;
            int mask = stack[sp].mask;
            int hi = n[0] | n[1] << 16;
            n += 2;
            int lo = n[0] | n[1] << 16;
            n += 2;
            if (mask == 0x803F) {
                n += 4;
                stack[sp].node = n + 1;
                sp++;
                stack[sp].mask = 0x803F;
                stack[sp].node = n + *n;
                sp++;
            } else {
                float planeHi = hi << 2;
                int zlo = n[0] | n[1] << 16;
                n += 2;
                int zhi = n[0] | n[1] << 16;
                n += 2;
                stack[sp].box[2][0] = zlo << 2;
                stack[sp].box[2][1] = zhi << 2;
                float old = stack[sp].box[axis][1];
                stack[sp].box[axis][1] = planeHi;
                int low = worldClipCubeToFrustum(stack[sp].box, mask);
                stack[sp].box[axis][1] = old;
                old = stack[sp].box[axis][0];
                stack[sp].box[axis][0] = lo << 2;
                int high = worldClipCubeToFrustum(stack[sp].box, mask);
                if (low) {
                    if (high) {
                        stack[sp + 1] = stack[sp];
                        stack[sp].box[axis][0] = old;
                        stack[sp].box[axis][1] = planeHi;
                        stack[sp].mask = low;
                        stack[sp].node = n + 1;
                        sp++;
                        stack[sp].mask = high;
                        stack[sp].node = n + *n;
                        sp++;
                    } else {
                        stack[sp].box[axis][0] = old;
                        stack[sp].box[axis][1] = planeHi;
                        stack[sp].mask = low;
                        stack[sp].node = n + 1;
                        sp++;
                    }
                } else if (high) {
                    stack[sp].mask = high;
                    stack[sp].node = n + *n;
                    sp++;
                }
            }
        } else {
            n++;
            int mask = stack[sp].mask;
            for (int k = h; k != 0; k--) {
                WorldEntry *e = &w->entries[*(unsigned short *)n++];
                if (mask != 0x803F) {
                    float box[3][2] = {{e->minX, e->maxX}, {e->minY, e->maxY}, {e->minZ, e->maxZ}};
                    if (!worldClipCubeToFrustum(box, mask))
                        continue;
                }
                if (e->flags & 0xC880)
                    continue;
                int page = e->page;
                if (page != 0) {
                    int slot = texturePageTable[page];
                    if (slot == -1) {
                        worldLastDrawSucceded = 0;
                    } else {
                        _texture *tex = (_texture *)(texturePageLoc[slot] + e->textureOffset);
                        if (tex && (tex->flags & 0x100) && tex->data == 0)
                            texCacheData(tex, page);
                    }
                }
            }
        }
    }
    worldTransformFrustum(&worldCameraMatrix);
}

// 1800.0 f24; before that D_0048007C was f24). What is left is when the constants are loaded: retail loads 1.0 early and
// 1800.0 only after the first call, ours the other way round (a local for 1.0 or for only one of the planes is worse).
// Takes the camera (position and orientation) and builds the view matrices of the world, of the characters and of the
// world's own objects (scaled by 4) from it.
#ifdef FAYDARK_PC
float cameraPulled;             // how much further back the camera stands than the game wants it (main/camera.cpp)
#endif
void worldSetViewMatricies(Point3 *pos, Matrix34 *cam)
{
#ifdef FAYDARK_PC
    cameraPulled = 0;
#endif
    worldCameraPos = *pos;
    Matrix34 m = *cam;
    matTrans(&m, -pos->x, -pos->y, -pos->z);
    worldCameraMatrix = m;
    float screenZ = worldScrz;
    Matrix44 v;
    matMakeViewMatrix(&v, 0.99999995f, 0.46666664f, screenZ, 1.0f, 4095.9375f, 18.0f, 1800.0f);
    matMul(&worldViewMatrix, &m, &v);
    matMakeCharViewMatrix(&v, 0.99999995f, 0.46666664f, screenZ, 1.0f, 4095.9375f, 18.0f, 1800.0f);
    matMul((Matrix44 *)worldCharViewMatrix, &m, &v);
    matMakeWorldViewMatrix(&v, 0.99999995f, 0.46666664f, screenZ, 1.0f, 4095.9375f, 18.0f, 1800.0f);
    matScale(&m, 4.0f);
    matMul(&worldWorldViewMatrix, &m, &v);
    worldTransformFrustum(&worldCameraMatrix);
}

// The point the view is centered on: 600 units along the camera's view direction.
void worldSetViewCenter()
{
#ifdef FAYDARK_PC
    // Where it would be with the game's own distance: around it the ground is loaded and the monsters wake up
    worldViewCenter = worldCameraPos + Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * (600.0f + cameraPulled);
    return;
#endif
    worldViewCenter = worldCameraPos + Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * 600.0f;
}

// Walks a ray through the height grids of the polysets near it, 240 units of horizontal distance at a time: each polyset's
// grid is entered where the ray crosses its edge and stepped one cell at a time until a sample is above the ray, which
// gives the distance (in units of the ray's horizontal length) at which it hit. A sample whose low bits match `mask` counts
// as a wall. Returns the distance along the ray to the nearest hit, -1 when there is none within maxDist.
float worldHitscan(_worldHeader *w, Point3 from, Point3 dir, float maxDist, int mask)
{
    dir.x *= 0.25f;
    dir.y *= 0.25f;
    float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
    if (len < 0.01f) {
        if (dir.z < 0.0f)
            return from.z - worldFindPointHeight(w, from);
        return -1.0f;
    }
    maxDist *= len;
    int steps = 0;
    int bits = mask << 16;
    float inv = 1.0f / len;
    float walked = 0.0f;
    dir *= inv;
    collisionFrame++;
    while (walked * 0.25f < maxDist) {
        if (steps++ >= 1001)
            return -1.0f;
        Point3 stop = from + dir * 240.0f;
        collisionPart *list[256];
        makeCollisionList(w, minF(from.x, stop.x), minF(from.y, stop.y), maxF(from.x, stop.x), maxF(from.y, stop.y), list, 256);
        float nearest = 1e+11f;
        float lowest;
        if (dir.z < 0.0f)
            lowest = -1e+7f;
        else
            lowest = from.z;
        for (int i = 0; list[i]; i++) {
            collisionPart *part = list[i];
            HeightMap *map = part->map;
            if ((!bits || !(part->flags & 4)) && (float)(map->maxH + part->height) < lowest)
                continue;
            Point2 r;
            Point2 rdir;
            short flags = part->flags;
            float dz = from.z - part->height;
            Point2 rel(from.x - part->posX, from.y - part->posY);
            float c = part->cosine * 0.00003051851f;
            float s = part->sine * 0.00003051851f;
            if (flags & 1) {
                r.x = rel.x * c + rel.y * s;
                r.y = rel.x * s - rel.y * c;
                rdir.x = dir.x * c + dir.y * s;
                rdir.y = dir.x * s - dir.y * c;
            } else {
                r.x = rel.x * c + rel.y * s;
                r.y = -rel.x * s + rel.y * c;
                rdir.x = dir.x * c + dir.y * s;
                rdir.y = -dir.x * s + dir.y * c;
            }
            r.x *= 0.25f;
            r.y *= 0.25f;
            int x0 = map->x0;
            int y0 = map->y0;
            int width = map->width;
            int height = map->height;
            int x1 = x0 + width;
            int y1 = y0 + height;
            float t = 0.0f;
            if (r.x < x0) {
                if (rdir.x <= 0.01f)
                    continue;
                float k = (x0 - r.x) / rdir.x;
                r += rdir * k;
                dz += dir.z * k;
                t += k;
            }
            if ((float)x1 < r.x) {
                if ((-0.01f) <= rdir.x)
                    continue;
                float k = (x1 - r.x) / rdir.x;
                r += rdir * k;
                dz += dir.z * k;
                t += k;
            }
            if (r.y < y0) {
                if (rdir.y <= 0.01f)
                    continue;
                float k = (y0 - r.y) / rdir.y;
                r += rdir * k;
                dz += dir.z * k;
                t += k;
            }
            if ((float)y1 < r.y) {
                if ((-0.01f) <= rdir.y)
                    continue;
                float k = (y1 - r.y) / rdir.y;
                r += rdir * k;
                dz += dir.z * k;
                t += k;
            }
            unsigned short *samples = (unsigned short *)map->samples;
            int stride = map->width;
            int ix = (int)r.x - x0;
            int iy = (int)r.y - y0;
            int outside = 0;
            int n = 1;
            do {
                if (ix < 0 || iy < 0 || ix >= width || iy >= height) {
                    if (outside++ >= 4)
                        break;
                } else {
                    int h = samples[iy * stride + ix] << 16;
                    if (dz < (float)((h >> 20) + (h & bits))) {
                        if (t < nearest)
                            nearest = t;
                        break;
                    }
                }
                t += 1.0f;
                r += rdir;
                ix = (int)r.x - map->x0;
                iy = (int)r.y - map->y0;
                dz += dir.z;
            } while (n++ < 1001);
        }
        if (nearest < 1e+10f) {
            float hit = nearest + walked * 0.25f;
            if (hit < maxDist)
                return hit * inv;
            return -1.0f;
        }
        walked += 240.0f;
        from = stop;
    }
    return -1.0f;
}

// Marches along the ray in steps of 240 units of horizontal distance, looks at every object in the
// box of each step and keeps the nearest one whose circle (radius, or 60 for ghosts flagged 0x40000) the ray crosses;
// returns the distance to it, or the world hit's when that is nearer, -1 when nothing was hit.
float worldHitscanWithObjects(_worldHeader *w, Point3 from, Point3 dir, float maxDist, GameObject *ignore,
                              GameObject **hit, int mask, int ghosts)
{
    if (maxDist <= 0.0f)
        return -1.0f;
    float wh = worldHitscan(w, from, dir, maxDist, mask);
    if (hit)
        *hit = 0;
    float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
    if (len < 0.01f)
        return -1.0f;
    float inv = 1.0f / len;
    Point3 u;
    vecScale(u, dir, inv);
    dir *= inv * 240.0f;
    Point3 cur = from;
    float best;
    if (wh < 0.0f)
        best = maxDist;
    else
        best = wh;
    GameObject *found = 0;
    GameObject *list[256];
    int n = (int)(best * len * (1.0f / 240.0f)) + 1;
    for (; n > 0; n--) {
        Point3 next;
        vecAdd(next, cur, dir);
        Point3 lo(minF(next.x, cur.x), minF(next.y, cur.y), -10000.0f);
        Point3 hi(maxF(next.x, cur.x), maxF(next.y, cur.y), 10000.0f);
        objectFindInBox(lo, hi, list, 256);
        for (int i = 0; list[i]; i++) {
            GameObject *o = list[i];
            if (o->flags & 5) {
                if (!ghosts)
                    continue;
                if (!(o->flags & 0x40000))
                    continue;
            }
            if (o == ignore)
                continue;
            float r = 60.0f;
            if (!(o->flags & 0x40000))
                r = o->radius;
            float dx = o->pos.x - from.x;
            float dy = o->pos.y - from.y;
            float side = fabsf(u.y * dx - u.x * dy);
            if (r < side)
                continue;
            float t = u.x * dx + u.y * dy;
            t -= sqrtf(r * r - side * side);
            if (t < 0.0f)
                continue;
            t *= inv;
            if (t < best) {
                best = t;
                found = o;
            }
        }
        cur = next;
    }
    if (hit)
        *hit = found;
    if (wh < 0.0f && !found)
        return -1.0f;
    return best;
}

float worldQueryLightMap(_worldHeader *header, Point3 pos)
{
    return 1.0f;
}

// Forgets the animated parts, the route queue and the dynamic lights.
void worldClear()
{
    routeClearStart = 0;
    rqTail = 0;
    rqHead = 0;
    worldWaterRainTimer = 0;
    routeEnable = 1;
    for (int i = 0; i < 64; i++) {
        worldAnimation[i].f28 = 0;
        worldAnimation[i].state.count = 0;
    }
    for (int i = 0; i < 16; i++) {
        lightDeactivate(&DynamicLightArray[i].light);
        DynamicLightArray[i].owner = 0;
        DynamicLightArray[i].lastUsed = 0;
    }
}

// Puts the world back as the level file had it: route grid cells keep only their flag byte, the water data and the
// bit-11 entries are released, every door is untaken and back at its own position and angle with its polyset's
// collision on, the animated parts are cleared and the water look is the default.
void worldReset(_worldHeader *w)
{
    int height = w->pathHeight;
    int width = w->pathWidth;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            w->pathCells[y * width + x] &= 0xFF;
        }
    }
    for (int i = 0; i < w->numEntries; i++) {
        WorldEntry *e = &w->entries[i];
        if (e->flags & 0x80) {
            WorldEntryData *data = e->data;
            if (data->patch) {
                data->patch->owner = 0;
                data->patch = 0;
            }
        }
        if (e->flags & 0x800)
            e->f04 = 0;
    }
    for (int i = 0; i < w->numDoors; i++) {
        WorldDoor *d = &w->doors[i];
        d->flags &= ~1;
        for (int k = 0; k < d->count; k++) {
            w->entries[d->first + k].doorX = d->x;
            w->entries[d->first + k].doorY = d->y;
            w->entries[d->first + k].doorZ = d->z;
            w->entries[d->first + k].doorCos = d->cosine;
            w->entries[d->first + k].doorSin = d->sine;
            clearPolysetFlags(w, d->polyset, 2);
        }
    }
    for (int i = 0; i < 64; i++) {
        worldAnimation[i].f28 = 0;
        worldAnimation[i].state.count = 0;
    }
    worldWaterWavyness = 0.0234375f;
    worldWaterBumpAmount = 41.0f;
    worldWaterBumpRadius = 4.0f;
    worldWaterBumpTimer = 6;
    worldWaterAlpha = 0x62;
    worldWaterColor = 0x808080;
    worldWaterWavyness2 = 0;
    worldWaterAlpha2 = 0;
    worldWaterColor2 = 0;
}

// Takes one use off the route grid cells under a circle of radius t (plus a margin).
void worldRemoveFromPaths(_worldHeader *w, Point3 p, float t)
{
    int wd = w->pathWidth;
    float s = 0.041666665f;
    int x0 = (int)((p.x - (t + 5.0f)) * s + 1.0f) - w->pathX;
    int x1 = (int)((p.x + t + 5.0f) * s + 1.0f) - w->pathX;
    int y1 = (int)((p.y + t + 5.0f) * s + 1.0f) - w->pathY;
    int y0 = (int)((p.y - (t + 5.0f)) * s + 1.0f) - w->pathY;
    for (int x = x0; x < x1; x++) {
        for (int y = y0; y < y1; y++) {
            int *cell = &w->pathCells[x + y * wd];
            int v = *cell;
            int users = v >> 16;
            if (users > 0)
                users = (short)(users - 1);
            *cell = (v & 0xFFFF) | (users << 16);
        }
    }
}

// Marks the route grid cells under a circle of radius t (plus a margin) as used once more (at most 16 users per cell).
void worldAddToPaths(_worldHeader *w, Point3 p, float t)
{
    int wd = w->pathWidth;
    float s = 0.041666665f;
    int x0 = (int)((p.x - (t + 5.0f)) * s + 1.0f) - w->pathX;
    int x1 = (int)((p.x + t + 5.0f) * s + 1.0f) - w->pathX;
    int y1 = (int)((p.y + t + 5.0f) * s + 1.0f) - w->pathY;
    int y0 = (int)((p.y - (t + 5.0f)) * s + 1.0f) - w->pathY;
    for (int x = x0; x < x1; x++) {
        for (int y = y0; y < y1; y++) {
            int *cell = &w->pathCells[x + y * wd];
            int v = *cell;
            int users = v >> 16;
            if (users < 16)
                users = (short)(users + 1);
            *cell = (v & 0xFFFF) | (users << 16);
        }
    }
}

// Draws the particle emitter a polyset stands for (its type is the low bits of dynLight, its position the polyset's x4
// y4 z4 / 4, mirrored by the flip bits of dirFlags). The emitter keeps its clock in nextChange and its on/off state in the top
// bit of dynLight.
void drawWorldParticleEmitter(PolysetHeader *ps)
{
    Point3 at;
    at.x = ps->x4 * 0.25f;
    at.y = ps->y4 * 0.25f;
    at.z = ps->z4 * 0.25f;
    ParticleEmitterData *data = ps->emitter;
    data->nextChange = ps->flags;
    data->on = ps->dynLight >> 31;
    drawParticleEmitter(at, EMITTER_DEF(ps->dynLight & 0x7FFFFFFF), data, frameNm, 0, (ps->dirFlags >> 16) & 1,
                        (ps->dirFlags >> 17) & 1, (ps->dirFlags >> 18) & 1);
    ps->flags = data->nextChange;
    if (data->on)
        ps->dynLight |= 0x80000000;
    else
        ps->dynLight &= 0x7FFFFFFF;
}

// The number of the dynamic light slot (of 16) the polyset uses: a polyset keeps its slot while nobody takes it; otherwise
// it takes the slot unused the longest.
int getDynamicLightNumber(PolysetHeader *ps)
{
    int slot = (ps->dynLight & 0x7FFFFFFF) - 1;
    if ((unsigned)slot >= 16) {
        int oldest = drawFrameNm;
        slot = 0;
        for (int i = 0; i < 16; i++) {
            if (DynamicLightArray[i].lastUsed < oldest) {
                oldest = DynamicLightArray[i].lastUsed;
                slot = i;
            }
        }
        PolysetHeader *prev = DynamicLightArray[slot].owner;
        if (prev)
            prev->dynLight &= 0x80000000;
        DynamicLightArray[slot].owner = ps;
        ps->dynLight = (ps->dynLight & 0x80000000) | (slot + 1);
    }
    DynamicLightArray[slot].lastUsed = drawFrameNm;
    return slot;
}

// Draws a dynamic light polyset: the light of its slot takes the radius its type asks for (steady, random, ramping or
// flipping between a minimum and a maximum every `period` frames), and a halo sprite is drawn when asked.
void drawWorldDynamicLight(PolysetHeader *ps)
{
    Point3 at(ps->x4 * 0.25f, ps->y4 * 0.25f, ps->z4 * 0.25f);
    DynamicLightData *d = (DynamicLightData *)(ParticleEmitterData *)ps->emitter;
    unsigned slot = getDynamicLightNumber(ps);
    if (slot >= 16)
        return;
    DynamicLight *dl = &DynamicLightArray[slot];     // a pointer: written in one expression, GCC's choice here depends on the text before it
    Light *l = &dl->light;
    int radius = (int)l->radius;
    switch (d->type) {
    case 0:
        radius = d->minRadius;
        break;
    case 1:
        if (frameNm > (int)ps->flags) {
            ps->flags = frameNm + d->period;
            eRandState = eRandState * 0x19660D + 0x3C6EF35F;
            radius = d->minRadius + (int)((d->maxRadius - d->minRadius) * ((int)(eRandState >> 16) * (1.0f / 65536.0f)));
        }
        break;
    case 2:
        if (frameNm > (int)ps->flags) {
            ps->flags = frameNm + d->period;
            if ((int)ps->dynLight < 0) {
                ps->dynLight &= 0x7FFFFFFF;
                radius = d->minRadius;
            } else {
                ps->dynLight |= 0x80000000;
                radius = d->maxRadius;
            }
        }
        if (d->period) {
            int dir = 1;
            if (ps->dynLight & 0x80000000)
                dir = -1;
            radius += dir * (d->maxRadius - d->minRadius) / d->period;
        }
        break;
    case 3:
        if (frameNm > (int)ps->flags) {
            ps->flags = frameNm + d->period;
            if (radius == d->minRadius)
                radius = d->maxRadius;
            else
                radius = d->minRadius;
        }
        break;
    case 4:
        break;
    }
    if (d->type != 4) {
        if (radius > 299)
            radius = 299;
        Point3 pos = at;
        if (radius < 0)
            radius = 0;
        float r = radius;
        short c0 = d->color[0], c1 = d->color[1], c2 = d->color[2], c3 = d->color[3];
        *(Point3 *)&l->x = pos;
        l->radius = r;
        l->worldRadius = r;
        float inv = 1.0f / (r * r);
        l->worldDirW = 0.0f;
        l->colR = c0;
        l->colG = c1;
        l->colB = c2;
        l->intensity = inv;
        l->worldDirZ = inv;
        l->colA = c3;
        l->worldCol[0] = c0;
        l->worldCol[1] = c1;
        l->worldCol[2] = c2;
        l->worldCol[3] = c3;
        l->mode = 0;
        lightAdd(l);
    }
    if (d->halo && lightHaloTexture) {
#ifdef FAYDARK_PC
#undef ADDRESS_SEED
#define ADDRESS_SEED(p) (0x6E9D68 + (int)slot * 0x44)        // the light's address on the PS2, so that the halo flickers as it does there
#endif
        int n = (int)(ef1Noise(ADDRESS_SEED(l) * 0x19660D + frameNm * 16 + 0x7EFE41) * 22.0f);
        P_FaceSprite(at, d->haloSize, d->haloSpin + (n << d->haloSpinShift), d->haloR, d->haloG, d->haloB,
                     d->haloA, lightHaloTexture, 0, 2);
    }
}
