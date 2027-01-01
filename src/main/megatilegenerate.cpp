// The generator that turns the megatile map into a level (unit main/megatileGenerate, 0x25C8E8...): collects the polysets, water squares and
// collision parts of every megatile and of the edging between them.
#include "../ptrint.h"
#include "light.h"
#include "texture.h"
#include "megatileinst.h"
#include "swap.h"

#define WATER_COUNT
#include "waterpolyset.h"
#include "megatileroot.h"
#include "kdtree.h"

// A cell of the automap.
struct MapTile {
    unsigned char kind : 5;
    unsigned char shape : 3;
    unsigned char turn : 4;
    unsigned char seen : 4;
};

// The generator's work space, behind the MGGlobals in the texture cache buffer.
struct Work {
    PolysetHeader polysets[0x5000];     // 0x000000
    collisionPart parts[0x2000];        // 0x12C000
    unsigned short partLists[0x10000];  // 0x174000
    WaterPolysetData water[0x2000];     // 0x194000
    short tree[0x10000];                // 0x2B4000
    TileLight lights[0x100];            // 0x2D4000
    int big[216][216];                  // 0x2D5C00
    char edges[216][216];               // 0x303500
    mgkdbbox boxes[0x5000];             // 0x30EB40
    char marks[0x5000];                 // 0x386B40
    int nPolysets;                      // 0x38BB40
    int nParts;
    int nPartLists;
    int nWater;
    int nTree;                          // 0x38BB50
    int nLights;
    short treeWork[1];                  // 0x38BB58
};

// While the level is built, pointers of the file hold the number of what they will point at.
#ifndef FAYDARK_PC
#define EMITTER_NUMBER(n) ((ParticleEmitterData *)(n))
#define LIST_NUMBER(n) ((short *)(n))
#else
template <class T> static inline FilePointer<T> fileNumber(int n)
{
    FilePointer<T> p;
    p.at = n;
    return p;
}
#define EMITTER_NUMBER(n) fileNumber<ParticleEmitterData>(n)
#define LIST_NUMBER(n) fileNumber<short>(n)
#endif

struct InstMapCell {
    MapTile *picture;           // 0x0: the 6 by 6 map pictures of the cell
    int rot;                    // 0x4
};

struct MapBounds {
    int x0, y0, x1, y1, w, h;
};


extern MGGlobals *mgg;
extern unsigned int eRandState;
extern int edgeoffsx[32];
extern int edgeoffsy[32];
extern const int edgingoffsetsx[32];
extern const int edgingoffsetsy[32];
namespace map {
extern MapTile maptiles[216][216];
extern const int flipper[8];
}

extern "C" void longjmp(int *, int);
void deprerotate(PolysetHeader *ps);
void prerotate(PolysetHeader *ps);
void translate(PolysetHeader *ps, int x, int y, int z);
void fixboundbox(PolysetHeader *ps);
extern "C" int rand();
void rotate(PolysetHeader *ps, int turns, int x, int y);
void doWatertile(WaterPolysetData *src, WaterPolysetData *dst, int rot);

static inline bool isFloor(int cell) { return (cell & 6) == 4; }
static inline bool isEmpty(int cell) { return !(cell & 4); }

// Puts a big piece (4 by 4 cells) wherever its pattern fits in one of the four turns: 1 = must not be free floor, 2 = must be, 3 = must be empty and
// is taken. There are two versions of the piece, of which one is picked at random.
void doBigUnitPlacement(int (*big)[216], char (*edges)[216], unsigned char (*pattern)[4][4], EdgingGeneral *eg, int setA, int setB, int &nPolysets,
                        PolysetHeader *polysets, int &nWater, WaterPolysetData *water, int &nParts, collisionPart *parts, int xA, int yA, int xB, int yB,
                        _worldHeader *world)
{
    for (int x = 0; x < (mgg->x1 - mgg->x0) * 6 + 20; x++) {
        for (int y = 0; y < (mgg->y1 - mgg->y0) * 6 + 20; y++) {
            for (int rot = 0; rot < 4; rot++) {
                for (int i = 0; i < 4; i++) {
                    for (int j = 0; j < 4; j++) {
                        switch (pattern[rot][j][i]) {
                        case 0:
                            break;
                        case 1:
                            if (isFloor(edges[x + i][y + j]))
                                goto next;
                            break;
                        case 2:
                            if (!isFloor(edges[x + i][y + j]))
                                goto next;
                            break;
                        case 3:
                            if (!isEmpty(edges[x + i][y + j]))
                                goto next;
                            break;
                        }
                    }
                }
                for (int i = 0; i < 4; i++) {
                    for (int j = 0; j < 4; j++) {
                        if (pattern[rot][j][i] == 3)
                            edges[x + i][y + j] |= 0x16;
                    }
                }
                {
                    int first = rand() % 2 != 0;
                    int set = first ? setA : setB;
                    int xo = first ? xA : xB;
                    int yo = first ? yA : yB;
                    for (int i = 0; i < eg->entries[set].count; i++) {
                        if (nPolysets == 0x5000)
                            longjmp(mgg->jmp, 0);
                        polysets[nPolysets] = ((PolysetHeader *)(WorldEntry *)world->entries)[eg->entries[set].list[i]];
                        deprerotate(&polysets[nPolysets]);
                        translate(&polysets[nPolysets], xo * 30, yo * 30, 0);
                        rotate(&polysets[nPolysets], rot, 2, 2);
                        translate(&polysets[nPolysets], (x + mgg->x0 * 6) * 30 - 330, (y + mgg->y0 * 6) * 30 - 330, 0);
                        int col = (polysets[nPolysets].x4 - mgg->x0 * 2880 + 5760) / 480;
                        int row = (polysets[nPolysets].y4 - mgg->y0 * 2880 + 5760) / 480;
                        if (polysets[nPolysets].lightFlags & 0x80) {
                            if (nWater == 0x2000)
                                longjmp(mgg->jmp, 0);
                            doWatertile((WaterPolysetData *)(ParticleEmitterData *)polysets[nPolysets].emitter, &water[nWater], 0);
                            polysets[nPolysets].emitter = EMITTER_NUMBER(nWater);
                            polysets[nPolysets].dirFlags &= ~0x10000;
                            polysets[nPolysets].dirFlags &= ~0x20000;
                            polysets[nPolysets].dirFlags &= ~0x40000;
                            nWater++;
                            if (!(polysets[nPolysets].lightFlags & 8)) {
                                big[col][row] = nPolysets;
                                edges[col][row] |= 8;
                            }
                        }
                        edges[col][row] |= 0x16;
                        prerotate(&polysets[nPolysets]);
                        fixboundbox(&polysets[nPolysets]);
                        ((WorldEntry *)&polysets[nPolysets])->page = ((WorldEntry *)&polysets[nPolysets])->page * 4 + rot;
                        nPolysets++;
                    }
                    for (int i = 0; i < eg->parts[set].count; i++) {
                        int dx = xo * 30;
                        int dy = yo * 30;
                        if (nParts == 0x2000)
                            longjmp(mgg->jmp, 0);
                        parts[nParts] = world->polysets[eg->parts[set].list[i]];
                        parts[nParts].posX += dx * 4;
                        parts[nParts].posY += dy * 4;
                        parts[nParts].minX += dx * 4;
                        parts[nParts].minY += dy * 4;
                        parts[nParts].maxX += dx * 4;
                        parts[nParts].maxY += dy * 4;
                        switch (rot) {
                        case 0:
                            break;
                        case 1:
                            swap(parts[nParts].cosine, parts[nParts].sine);
                            parts[nParts].cosine *= -1;
                            swap(parts[nParts].posX, parts[nParts].posY);
                            swap(parts[nParts].minX, parts[nParts].minY);
                            swap(parts[nParts].maxX, parts[nParts].maxY);
                            parts[nParts].posX = 240 - parts[nParts].posX;
                            parts[nParts].minX = 240 - parts[nParts].minX;
                            parts[nParts].maxX = 240 - parts[nParts].maxX;
                            break;
                        case 2:
                            parts[nParts].cosine *= -1;
                            parts[nParts].sine *= -1;
                            parts[nParts].posX = 240 - parts[nParts].posX;
                            parts[nParts].minX = 240 - parts[nParts].minX;
                            parts[nParts].maxX = 240 - parts[nParts].maxX;
                            parts[nParts].posY = 240 - parts[nParts].posY;
                            parts[nParts].minY = 240 - parts[nParts].minY;
                            parts[nParts].maxY = 240 - parts[nParts].maxY;
                            break;
                        case 3:
                            swap(parts[nParts].cosine, parts[nParts].sine);
                            parts[nParts].sine *= -1;
                            swap(parts[nParts].posX, parts[nParts].posY);
                            swap(parts[nParts].minX, parts[nParts].minY);
                            swap(parts[nParts].maxX, parts[nParts].maxY);
                            parts[nParts].posY = 240 - parts[nParts].posY;
                            parts[nParts].minY = 240 - parts[nParts].minY;
                            parts[nParts].maxY = 240 - parts[nParts].maxY;
                            break;
                        }
                        int mx = (x + mgg->x0 * 6) * 120 - 1320;
                        int my = (y + mgg->y0 * 6) * 120 - 1320;
                        parts[nParts].posX += mx;
                        parts[nParts].posY += my;
                        parts[nParts].minX += mx;
                        parts[nParts].minY += my;
                        parts[nParts].maxX += mx;
                        parts[nParts].maxY += my;
                        if (parts[nParts].minX > parts[nParts].maxX)
                            swap(parts[nParts].minX, parts[nParts].maxX);
                        if (parts[nParts].minY > parts[nParts].maxY)
                            swap(parts[nParts].minY, parts[nParts].maxY);
                        nParts++;
                    }
                }
            next:;
            }
        }
    }
}

// The picture of an automap cell when the tile under it is turned.
static inline int turnedShape(int rot, int shape)
{
    int turned;
    switch (rot) {
    case 0:
        turned = shape;
        break;
    case 1:
        turned = map::flipper[shape];
        break;
    case 2:
        turned = map::flipper[map::flipper[shape]];
        break;
    case 3:
        turned = map::flipper[map::flipper[map::flipper[shape]]];
        break;
    }
    return turned;
}

// Copies the picture of one cell to the automap.
static inline void copyPicture(int row, int col, MapTile *from, int rot)
{
    map::maptiles[row][col].kind = from->kind;
    map::maptiles[row][col].turn = from->turn;
    map::maptiles[row][col].shape = turnedShape(rot, from->shape);
}

// The same for a cell of the level proper: the automap has a margin of 12 cells around it.
static inline void copyInner(int row, int col, MapTile *from, int rot)
{
    map::maptiles[row + 12][col + 12].kind = from->kind;
    map::maptiles[row + 12][col + 12].turn = from->turn;
    map::maptiles[row + 12][col + 12].shape = turnedShape(rot, from->shape);
}

// Puts the edging pieces on every cell that touches a solid one (bit 2 of `edges` without bit 4).
void makeLayer(int (*big)[216], char (*edges)[216], EdgingGeneral *eg, int &nPolysets, PolysetHeader *polysets, int &nWater, WaterPolysetData *water,
               int &nParts, collisionPart *parts, _worldHeader *world)
{
    MapTile (*pictures)[6][6] = (MapTile (*)[6][6])(void *)world->mapTiles;
    for (int x = 1; x < (mgg->x1 - mgg->x0) * 6 + 23; x++) {
        for (int y = 1; y < (mgg->y1 - mgg->y0) * 6 + 23; y++) {
            if (edges[x][y] & 4)
                continue;
            if ((edges[x - 1][y + 1] & 0x14) == 4 || (edges[x + 1][y + 1] & 0x14) == 4 || (edges[x + 1][y - 1] & 0x14) == 4 ||
                (edges[x - 1][y - 1] & 0x14) == 4 || (edges[x][y + 1] & 0x14) == 4 || (edges[x + 1][y] & 0x14) == 4 ||
                (edges[x][y - 1] & 0x14) == 4 || (edges[x - 1][y] & 0x14) == 4) {
                int set = 0;
                if (mgrg->theme != 3) {
                    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
                    set = ((eRandState >> 16) & 1) * 16;
                }
                for (int i = 0; i < eg->entries[set].count; i++) {
                    if (nPolysets == 0x5000)
                        longjmp(mgg->jmp, 0);
                    polysets[nPolysets] = ((PolysetHeader *)(WorldEntry *)world->entries)[eg->entries[set].list[i]];
                    deprerotate(&polysets[nPolysets]);
                    int dx = (-eg->x * 6 - edgeoffsx[set]) * 30;
                    int dy = (-eg->y * 6 + edgeoffsy[set]) * 30 - 150;
                    translate(&polysets[nPolysets], dx, dy, 0);
                    translate(&polysets[nPolysets], (x + mgg->x0 * 6) * 30 - 360, (y + mgg->y0 * 6) * 30 - 360, 0);
                    int col = (polysets[nPolysets].x4 - mgg->x0 * 2880 + 5760) / 480;
                    int row = (polysets[nPolysets].y4 - mgg->y0 * 2880 + 5760) / 480;
                    if (polysets[nPolysets].lightFlags & 0x80) {
                        if (nWater == 0x2000)
                            longjmp(mgg->jmp, 0);
                        doWatertile((WaterPolysetData *)(ParticleEmitterData *)polysets[nPolysets].emitter, &water[nWater], 0);
                        polysets[nPolysets].emitter = EMITTER_NUMBER(nWater);
                        polysets[nPolysets].dirFlags &= ~0x10000;
                        polysets[nPolysets].dirFlags &= ~0x20000;
                        polysets[nPolysets].dirFlags &= ~0x40000;
                        nWater++;
                        if (!(polysets[nPolysets].lightFlags & 8)) {
                            big[col][row] = nPolysets;
                            edges[col][row] |= 8;
                        }
                    }
                    prerotate(&polysets[nPolysets]);
                    fixboundbox(&polysets[nPolysets]);
                    ((WorldEntry *)&polysets[nPolysets])->page *= 4;
                    nPolysets++;
                    edges[col][row] |= 0x16;
                    copyPicture(row, col, &pictures[mgrg->items[eg->tile].map[0][0].mapTiles][edgingoffsetsy[set]][edgingoffsetsx[set]], 0);
                }
                for (int i = 0; i < eg->parts[set].count; i++) {
                    if (nParts == 0x2000)
                        longjmp(mgg->jmp, 0);
                    parts[nParts] = world->polysets[eg->parts[set].list[i]];
                    int dx = (-eg->x * 6 - edgeoffsx[set]) * 120;
                    int dy = (-eg->y * 6 + edgeoffsy[set]) * 120 - 600;
                    parts[nParts].posX += dx;
                    parts[nParts].posY += dy;
                    parts[nParts].minX += dx;
                    parts[nParts].minY += dy;
                    parts[nParts].maxX += dx;
                    parts[nParts].maxY += dy;
                    int mx = (x + mgg->x0 * 6) * 120 - 1440;
                    int my = (y + mgg->y0 * 6) * 120 - 1440;
                    parts[nParts].posX += mx;
                    parts[nParts].posY += my;
                    parts[nParts].minX += mx;
                    parts[nParts].minY += my;
                    parts[nParts].maxX += mx;
                    parts[nParts].maxY += my;
                    nParts++;
                }
            }
        }
    }
    for (int x = 0; x < (mgg->x1 - mgg->x0) * 6 + 24; x++) {
        for (int y = 0; y < (mgg->y1 - mgg->y0) * 6 + 24; y++) {
            if (edges[x][y] & 0x10)
                edges[x][y] &= ~0x12;
        }
    }
}

extern unsigned int syncRandState;
extern unsigned long lastSeed;
extern unsigned int megatileSeed;
extern int megatileRot;
extern int runs;
extern int memruns;
extern char levelName[];
extern short texmap[];
extern short texmapstart;
extern short texmapend;
extern InstMapCell instmap[32][32];
extern MapBounds instmap_bounds;
extern MapTile zeroTile[6][6];
extern unsigned char edgearray[256];    // for each mask of neighbours the piece (low bits) and the turns it fits in (high bits)
extern unsigned char edgebpp[16];       // for each set of turns how many there are
extern unsigned char edgerotis[4];      // the bit of each turn
extern unsigned char edgeBigCorner[4][4][4];
extern unsigned char edgeBigNiche[4][4][4];
extern unsigned char edgeBigOutercorn[4][4][4];
extern unsigned char edgeLong[4][4][4];
extern const int mt_dx[4];
extern const int mt_dy[4];
extern float mt_ebx[256];
extern float mt_eby[256];
extern char *mt_dyndat;
extern int megatile_ramkmax;
namespace map {
extern Point2 mapOffset;
extern int mapwidth;
extern int mapheight;
}

extern "C" int setjmp(int *);
extern "C" int strcmp(const char *, const char *);
extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);
extern "C" char *strcpy(char *, const char *);
extern "C" __SIZE_TYPE__ strlen(const char *);
extern "C" int sprintf(char *, const char *, ...);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);
extern "C" double floor(double);
extern "C" double ceil(double);
void memCheckHeapReal(const char *, int);
void _engineCheckStack(const char *file, int line);
void *memAlloc(int size, char *name);
void memDumpHeap(void);
void *textureLockCacheBufferImmediate(void);
void textureReleaseCacheBuffer(void);
void texAddAlwaysLoadedPage(int page);
void mtcChoosestart(char *name);
void floodclear(char (*edges)[216], int x, int y);
int getSegmentBlocks(_worldHeader *world, int x, int y);
int megatileKDTreeGenerate(PolysetHeader *polysets, int n, short *tree, int *nTree, short *work, int max, mgkdbbox *boxes, char *marks);

#define CHECK_HEAP(line) memCheckHeapReal("megatile.cc", line)
#define CHECK_STACK(line) _engineCheckStack("megatile.cc", line)
#define LEVEL (levelName + 0x51)
#define VARIANT (LEVEL + 0x50)
#define LEVEL_ROT LEVEL[0xA0]
#define FAIL() longjmp(mgg->jmp, 0)

static inline unsigned int eRandNext(void)
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState;
}

static inline unsigned int eRand(void) { return eRandNext() >> 16; }

static inline float eRandFloat(void) { return (int)eRand() * (1.0f / 65536.0f); }

static inline unsigned int eRandLong(void)
{
    unsigned int high = eRandNext() >> 16 << 16;
    return high | eRandNext() >> 16;
}

static inline void dumpSeeds(void)
{
    char line[100];
    scePrintf("BEGIN SEED LIST\n");
    for (int i = 0; i < 128 && strlen(levelSeeds[i].area); i++) {
        sprintf(line, "%20s:%-5s %08x %d\n", levelSeeds[i].area, levelSeeds[i].from, levelSeeds[i].seed, levelSeeds[i].rot);
        scePrintf("%s", line);
    }
    scePrintf("END SEED LIST\n");
}

// The column and the row of a 6 by 6 picture that is turned.
static inline int turnedColumn(int rot, int row, int col)
{
    switch (rot) {
    case 0:
        return col;
    case 1:
        return row;
    case 2:
        return 5 - col;
    case 3:
        return 5 - row;
    }
    return 0;
}

static inline int turnedRow(int rot, int row, int col)
{
    switch (rot) {
    case 0:
        return row;
    case 1:
        return 5 - col;
    case 2:
        return 5 - row;
    case 3:
        return col;
    }
    return 0;
}

// The number of a neighbouring water square, -1 when there is none.
static inline int atLeastNone(int n)
{
    if (n < -1)
        n = -1;
    return n;
}

static inline int withBit(int mask, bool set, int bit)
{
    return set ? mask | bit : mask;
}

// Some values are worked out and not used, left over from checks. The beta, Europe and the demo of Return to Arms (other code) have traces of them too.
// - `waterOnly`: retail still works out the first three neighbours' tests (0x261f58..0x261fd4); which field of the one below was tested is a guess.
// - `inTile`, in front of rotate(): retail and the demo show a condition of two parts or more that reads the polyset first (0x25f968..0x25f9b4); what it
//   compared is a guess. `turnedX`, `turnedY` behind rotate(): a field of the polyset was read there (operand order of the addu at 0x25fa14).
// Builds a random level out of megatiles: grows the layout from a start tile, copies the polysets, collision parts and lights of every tile to its
// place, closes the borders with edging and makes the world's grids and tree. Starts again with another seed when the layout fails.
void megatileGenerate(_worldHeader *world)
{
    int i, j, k, l;
    eRandState = syncRandState;
    lastSeed = 0;
    CHECK_HEAP(913);
    CHECK_STACK(914);
    unsigned int seed = eRandLong();
    runs = 0;
    memruns = 0;
    dumpSeeds();

    for (i = 0; i < 128; i++) {
        if (strcmp(levelSeeds[i].area, LEVEL) == 0 && strcmp(levelSeeds[i].from, VARIANT) == 0)
            break;
        if (strlen(levelSeeds[i].area) == 0)
            break;
    }
    unsigned int *seedAt;
    int canRetry;
    if (strcmp(LEVEL, "hate2") == 0) {
        LEVEL_ROT = -1;
        eRandState = seed;
        seedAt = &seed;
        canRetry = 1;
        megatileSeed = seed;
        megatileRot = -1;
    } else if (strcmp(levelSeeds[i].area, LEVEL) == 0) {
        seedAt = 0;
        canRetry = 0;
        eRandState = levelSeeds[i].seed;
        lastSeed = levelSeeds[i].seed;
        LEVEL_ROT = levelSeeds[i].rot;
        megatileRot = LEVEL_ROT;
        megatileSeed = levelSeeds[i].seed;
    } else {
        strcpy(levelSeeds[i].area, LEVEL);
        strcpy(levelSeeds[i].from, VARIANT);
        if (lastSeed)
            eRandState = lastSeed;
        canRetry = 1;
        seedAt = &levelSeeds[i].seed;
        levelSeeds[i].seed = eRandLong();
        levelSeeds[i].rot = LEVEL_ROT;
        megatileRot = levelSeeds[i].rot;
        lastSeed = levelSeeds[i].seed;
        megatileSeed = levelSeeds[i].seed;
        eRandState = levelSeeds[i].seed;
    }

    mgg = (MGGlobals *)textureLockCacheBufferImmediate();
    Work *w = (Work *)(mgg + 1);
    while ((ptrint)w & 0xF)
        w = (Work *)((char *)w + 1);
    CHECK_STACK(997);
    PolysetHeader *polysets = w->polysets;
    collisionPart *parts = w->parts;
    unsigned short *partLists = w->partLists;
    WaterPolysetData *water = w->water;
    int &nPolysets = w->nPolysets;
    int &nParts = w->nParts;
    int &nPartLists = w->nPartLists;
    int &nWater = w->nWater;
    if (setjmp(mgg->jmp)) {
        scePrintf("Failed map, reseeding\n");
        scePrintf("level is %s_%s\n", LEVEL, VARIANT);
        dumpSeeds();
        if (!canRetry)
            *(int *)0 = 0;
        unsigned int next = eRandLong();
        *seedAt = next;
        eRandState = next;
        lastSeed = next;
        megatileSeed = next;
        runs++;
    }

    // the layout
    mgg->init();
    texClearAlwaysLoadedPages();
    CHECK_STACK(1015);
    nPolysets = 0;
    nParts = 0;
    nPartLists = 0;
    nWater = 0;
    w->nLights = 0;
    {
        int cycles = 0;
        int fitting = 0;
        char start[16];
        mtcChoosestart(start);
        int bank;
        for (bank = 0; bank < mgrg->nBanks; bank++) {
            if (strcmp(mgrg->banks[bank].name, start) == 0)
                break;
        }
        CHECK_STACK(1035);
        int total = 0;
        for (i = 0; i < mgrg->banks[bank].count; i++) {
            if (LEVEL_ROT == -1 || LEVEL_ROT == mgrg->banks[bank].insts[i].orient)
                fitting++;
            total++;
        }
        if (fitting == 0 && total != 0) {
            LEVEL_ROT = -1;
            fitting = total;
        }
        CHECK_STACK(1066);
        fitting = (int)(fitting * eRandFloat());
        MegatileInst *inst = 0;
        for (i = 0; i < mgrg->banks[bank].count; i++) {
            if (LEVEL_ROT == -1 || LEVEL_ROT == mgrg->banks[bank].insts[i].orient) {
                if (fitting-- == 0)
                    inst = &mgrg->banks[bank].insts[i];
            }
        }
        int exit;
        if (inst->tile->exitCount)
            exit = (int)(inst->tile->exitCount * eRandFloat());
        else
            exit = -1;
        MGInst *first = mgg->createNewInstance(inst, 0, 0, 0, 0, 0.0f, 0, exit, 0);
        if (first->init(mgg)) {
            runs--;
            FAIL();
        }
        mgg->activate(first);
        CHECK_STACK(1086);
        while (mgg->pad_E34DC) {
            mgg->cycle();
            cycles++;
            if (cycles > 100)
                break;
        }
        if (!mgg->used[0] || mgg->pad_E34DC)
            FAIL();
    }
    CHECK_STACK(1116);

    // one of the listed tiles becomes a special one
    switch (mgrg->extra.mode) {
    case 0:
        break;
    case 1: {
        int best = 0;
        int n = 0;
        for (i = 0; i < 32; i++) {
            if (mgg->used[i]) {
                for (l = 0; l < mgrg->extra.count; l++) {
                    if (strcmp((char *)mgrg->extra.list[l], mgg->inst[i].mega->name) == 0)
                        break;
                }
                if (l != mgrg->extra.count) {
                    n++;
                    if (eRandFloat() < 1 / n)
                        best = i;
                }
            }
        }
        if (n == 0)
            FAIL();
        int x = mgg->inst[best].x;
        int y = mgg->inst[best].y;
        mgg->remove(mgg->inst[best].mega, x, y);
        int bank;
        for (bank = 0; bank < mgrg->nBanks; bank++) {
            if (strcmp(mgrg->banks[bank].name, "special") == 0)
                break;
        }
        int fitting = 0;
        for (int k = 0; k < mgrg->banks[bank].count; k++) {
            if (mgg->test(x, y, &mgrg->banks[bank].insts[k]))
                fitting++;
        }
        if (fitting == 0)
            FAIL();
        fitting = (int)(fitting * eRandFloat());
        for (int k = 0; k < mgrg->banks[bank].count; k++) {
            if (mgg->test(x, y, &mgrg->banks[bank].insts[k])) {
                if (fitting-- == 0) {
                    mgg->inst[best].mega = &mgrg->banks[bank].insts[k];
                    mgg->place(mgg->inst[best].mega, x, y, &mgg->inst[best]);
                    break;
                }
            }
        }
        break;
    }
    }
    CHECK_STACK(1199);

    // the texture map
    texmapstart = mgg->y0 * 100 + 5000;
    texmapend = mgg->y1 * 100 + 5000;
    for (i = texmapstart; i < texmapend; i++)
        texmap[i - texmapstart] = 0;
    CHECK_HEAP(1206);
    CHECK_STACK(1207);
    for (i = 0; i < 32; i++) {
        if (mgg->used[i]) {
            int x = mgg->inst[i].x;
            int y = mgg->inst[i].y;
            int n;
            int one[4][4];
            int other[4][4];
            int (*from)[4] = one;
            int (*to)[4] = other;
            int orient = mgg->inst[i].mega->orient;
            Megatile *tile = mgg->inst[i].mega->tile;
            for (k = 0; k < tile->width; k++) {
                for (l = 0; l < tile->height; l++) {
                    if (tile->solid[k][l]) {
                        n = (int)floor(tile->x * (1.0f / 30.0f) * (1.0f / 6.0f) + 0.5) + k;
                        n += ((int)floor(tile->y * (1.0f / 30.0f) * (1.0f / 6.0f) + 0.5) + l) * 100;
                        from[k][l] = ((n + 5050) << 2) + orient;
                    } else {
                        from[k][l] = -1;
                    }
                }
            }
            int rows, cols;
            rows = tile->width;
            cols = tile->height;
            for (n = 0; n < orient; n++) {
                for (k = 0; k < rows; k++) {
                    for (l = 0; l < cols; l++)
                        to[cols - l - 1][k] = from[k][l];
                }
                int (*t)[4] = from;
                from = to;
                to = t;
                swap(rows, cols);
            }
            for (k = 0; k < rows; k++) {
                for (l = 0; l < cols; l++) {
                    if (from[k][l] != -1)
                        texmap[(y - mgg->y0 + l) * 100 + (k + x) + 50] = from[k][l];
                }
            }
        }
    }

    int cellsX = (mgg->x1 - mgg->x0) * 6 + 24;
    int cellsY = (mgg->y1 - mgg->y0) * 6 + 24;
    int (*big)[216] = w->big;
    char (*edges)[216] = w->edges;
    CHECK_STACK(1279);
    CHECK_HEAP(1280);
    memset(big, -1, sizeof(w->big));
    memset(edges, 0, sizeof(w->edges));
    CHECK_STACK(1285);
    CHECK_HEAP(1286);

    // which tile covers each cell of the map
    instmap_bounds.x0 = mgg->x0;
    instmap_bounds.y0 = mgg->y0;
    instmap_bounds.x1 = mgg->x1;
    instmap_bounds.y1 = mgg->y1;
    instmap_bounds.w = instmap_bounds.x1 - instmap_bounds.x0;
    instmap_bounds.h = instmap_bounds.y1 - instmap_bounds.y0;
    map::mapOffset.x = -instmap_bounds.x0 * 6 + 12;
    map::mapOffset.y = -instmap_bounds.y0 * 6 + 12;
    map::mapwidth = instmap_bounds.w * 6 + 24;
    map::mapheight = instmap_bounds.h * 6 + 24;
    CHECK_HEAP(1301);
    CHECK_STACK(1302);
    memset(instmap, 0, sizeof(instmap));
    memset(zeroTile, 0, sizeof(zeroTile));
    CHECK_HEAP(1308);
    CHECK_STACK(1309);
    MapTile (*pictures)[6][6] = (MapTile (*)[6][6])(void *)world->mapTiles;
    for (int y = 0; y < mgg->y1 - mgg->y0; y++) {
        for (int x = 0; x < mgg->x1 - mgg->x0; x++) {
            MGInst *inst = (MGInst *)*mgg->get(x + mgg->x0, y + mgg->y0);
            if (inst && pictures) {
                int cx = x + mgg->x0 - inst->x;
                int cy = y + mgg->y0 - inst->y;
                switch (inst->mega->orient) {
                case 0:
                    break;
                case 1:
                    swap(cx, cy);
                    cy = inst->mega->tile->height - cy - 1;
                    break;
                case 2:
                    cx = inst->mega->tile->width - cx - 1;
                    cy = inst->mega->tile->height - cy - 1;
                    break;
                case 3:
                    swap(cx, cy);
                    cx = inst->mega->tile->width - cx - 1;
                    break;
                }
                instmap[y][x].picture = pictures[inst->mega->tile->map[cy][cx].mapTiles][0];
                instmap[y][x].rot = inst->mega->orient;
            } else {
                instmap[y][x].picture = zeroTile[0];
            }
        }
    }
    CHECK_HEAP(1342);
    CHECK_STACK(1343);

    // the contents of the tiles
    for (i = 0; i < 32; i++) {
        if (mgg->used[i]) {
            Megatile *tile = mgg->inst[i].mega->tile;
            int firstPolyset = nPolysets;
            for (j = 0; j < tile->nPolysets; j++) {
                if (nPolysets == 0x5000)
                    FAIL();
                polysets[nPolysets] = ((PolysetHeader *)(WorldEntry *)world->entries)[tile->polysets[j]];
                deprerotate(&polysets[nPolysets]);
                translate(&polysets[nPolysets], -(int)tile->x, -(int)tile->y, 0);
                bool inTile = polysets[nPolysets].x4 >= 0 && polysets[nPolysets].x4 < tile->width * 2880 &&
                              polysets[nPolysets].y4 >= 0 && polysets[nPolysets].y4 < tile->height * 2880;     // not used
                rotate(&polysets[nPolysets], mgg->inst[i].mega->orient, tile->width * 6, tile->height * 6);
                int turnedX = polysets[nPolysets].x4;   // not used
                int turnedY = polysets[nPolysets].y4;
                translate(&polysets[nPolysets], mgg->inst[i].x * 180, mgg->inst[i].y * 180, mgg->inst[i].a * 15);
                fixboundbox(&polysets[nPolysets]);
                int x0 = (int)(polysets[nPolysets].box.min.x + 40.0f);
                int y0 = (int)(polysets[nPolysets].box.min.y + 40.0f);
                int x1 = (int)(polysets[nPolysets].box.max.x - 40.0f);
                int y1 = (int)(polysets[nPolysets].box.max.y - 40.0f);
                int col = polysets[nPolysets].x4;
                int row = polysets[nPolysets].y4;
                x0 = x0 - mgg->x0 * 720 + 720;
                y0 = y0 - mgg->y0 * 720 + 720;
                x1 = x1 - mgg->x0 * 720 + 720;
                y1 = y1 - mgg->y0 * 720 + 720;
                col = col - mgg->x0 * 2880 + 2880;
                row = row - mgg->y0 * 2880 + 2880;
                x0 /= 120;
                y0 /= 120;
                x1 /= 120;
                y1 /= 120;
                col /= 480;
                row /= 480;
                x0 -= 6;
                y0 -= 6;
                x1 -= 5;
                y1 -= 5;
                col -= 6;
                row -= 6;
                if ((y1 - y0) * (x1 - x0) >= 26)
                    polysets[nPolysets].lightFlags |= 0x20000;
                if (x0 == x1) {
                    x0 = col;
                    x1 = col + 1;
                }
                if (y0 == y1) {
                    y0 = row;
                    y1 = row + 1;
                }
                if (!(polysets[nPolysets].lightFlags & 0x24000)) {
                    for (int x = x0; x < x1; x++) {
                        for (int y = y0; y < y1; y++) {
                            edges[x + 12][y + 12] |= 4;
                            if (polysets[nPolysets].lightFlags & 4)
                                edges[x + 12][y + 12] |= 2;
                        }
                    }
                }
                if (polysets[nPolysets].lightFlags & 0x80) {
                    if (nWater == 0x2000)
                        FAIL();
                    doWatertile((WaterPolysetData *)(ParticleEmitterData *)polysets[nPolysets].emitter, &water[nWater], mgg->inst[i].mega->orient);
                    polysets[nPolysets].emitter = EMITTER_NUMBER(nWater);
                    polysets[nPolysets].dirFlags &= ~0x10000;
                    polysets[nPolysets].dirFlags &= ~0x20000;
                    polysets[nPolysets].dirFlags &= ~0x40000;
                    nWater++;
                    if (!(polysets[nPolysets].lightFlags & 8)) {
                        big[col + 12][row + 12] = nPolysets;
                        edges[col + 12][row + 12] |= 8;
                    }
                }
                prerotate(&polysets[nPolysets]);
                fixboundbox(&polysets[nPolysets]);
                ((WorldEntry *)&polysets[nPolysets])->page = ((WorldEntry *)&polysets[nPolysets])->page * 4 + mgg->inst[i].mega->orient;
                nPolysets++;
            }
            for (j = 0; j < tile->nLights; j++) {
                if (w->nLights == 0x100)
                    FAIL();
                w->lights[w->nLights] = tile->lights[j];
                TileLight *light = &w->lights[w->nLights];
                light->polyset += firstPolyset;
                light->part += nParts;
                switch (mgg->inst[i].mega->orient) {
                case 0:
                    break;
                case 1:
                    swap(light->dx, light->dy);
                    light->dx *= -1;
                    break;
                case 2:
                    light->dx *= -1;
                    light->dy *= -1;
                    break;
                case 3:
                    swap(light->dx, light->dy);
                    light->dy *= -1;
                    break;
                }
                light->x = polysets[light->polyset].x4;
                light->y = polysets[light->polyset].y4;
                light->z = polysets[light->polyset].z4;
                w->nLights++;
            }
            for (j = 0; j < tile->nParts; j++) {
                if (nParts == 0x2000)
                    FAIL();
                parts[nParts] = world->polysets[tile->parts[j]];
                int dx = (int)tile->x * 4;
                int dy = (int)tile->y * 4;
                parts[nParts].posX -= dx;
                parts[nParts].posY -= dy;
                parts[nParts].minX -= dx;
                parts[nParts].minY -= dy;
                parts[nParts].maxX -= dx;
                parts[nParts].maxY -= dy;
                switch (mgg->inst[i].mega->orient) {
                case 0:
                    break;
                case 1:
                    swap(parts[nParts].cosine, parts[nParts].sine);
                    parts[nParts].cosine *= -1;
                    swap(parts[nParts].posX, parts[nParts].posY);
                    swap(parts[nParts].minX, parts[nParts].minY);
                    swap(parts[nParts].maxX, parts[nParts].maxY);
                    parts[nParts].posX = tile->height * 720 - parts[nParts].posX;
                    parts[nParts].minX = tile->height * 720 - parts[nParts].minX;
                    parts[nParts].maxX = tile->height * 720 - parts[nParts].maxX;
                    break;
                case 2:
                    parts[nParts].cosine *= -1;
                    parts[nParts].sine *= -1;
                    parts[nParts].posX = tile->width * 720 - parts[nParts].posX;
                    parts[nParts].minX = tile->width * 720 - parts[nParts].minX;
                    parts[nParts].maxX = tile->width * 720 - parts[nParts].maxX;
                    parts[nParts].posY = tile->height * 720 - parts[nParts].posY;
                    parts[nParts].minY = tile->height * 720 - parts[nParts].minY;
                    parts[nParts].maxY = tile->height * 720 - parts[nParts].maxY;
                    break;
                case 3:
                    swap(parts[nParts].cosine, parts[nParts].sine);
                    parts[nParts].sine *= -1;
                    swap(parts[nParts].posX, parts[nParts].posY);
                    swap(parts[nParts].minX, parts[nParts].minY);
                    swap(parts[nParts].maxX, parts[nParts].maxY);
                    parts[nParts].posY = tile->width * 720 - parts[nParts].posY;
                    parts[nParts].minY = tile->width * 720 - parts[nParts].minY;
                    parts[nParts].maxY = tile->width * 720 - parts[nParts].maxY;
                    break;
                }
                parts[nParts].posX += mgg->inst[i].x * 720;
                parts[nParts].posY += mgg->inst[i].y * 720;
                parts[nParts].height += mgg->inst[i].a * 60;
                parts[nParts].minX += mgg->inst[i].x * 720;
                parts[nParts].minY += mgg->inst[i].y * 720;
                parts[nParts].maxX += mgg->inst[i].x * 720;
                parts[nParts].maxY += mgg->inst[i].y * 720;
                if (parts[nParts].minX > parts[nParts].maxX)
                    swap(parts[nParts].minX, parts[nParts].maxX);
                if (parts[nParts].minY > parts[nParts].maxY)
                    swap(parts[nParts].minY, parts[nParts].maxY);
                nParts++;
            }
        }
    }
    CHECK_STACK(1691);

    // the map pictures
    memset(map::maptiles, 0, sizeof(map::maptiles));
    for (j = 0; j < instmap_bounds.h; j++) {
        for (int x = 0; x < instmap_bounds.w; x++) {
            int rot = instmap[j][x].rot;
            MapTile *picture = instmap[j][x].picture;
            for (int r = 0; r < 6; r++) {
                for (int c = 0; c < 6; c++) {
                    int u = turnedColumn(rot, r, c);
                    int v = turnedRow(rot, r, c);
                    copyInner(j * 6 + r, x * 6 + c, &picture[v * 6 + u], rot);
                }
            }
        }
    }
    CHECK_HEAP(1712);
    CHECK_STACK(1713);
    if (strncmp(LEVEL, "lava2", 5) == 0 || strncmp(LEVEL, "lava1", 5) == 0) {
        for (int k = 0; k < 2; k++)
            makeLayer(big, edges, mgrg->edging, nPolysets, polysets, nWater, water, nParts, parts, world);
    }
    CHECK_STACK(1742);

    // the edging
    switch (mgrg->theme) {
    case 0:
        break;
    case 3: {
        EdgingGeneral *eg = mgrg->edging;
        doBigUnitPlacement(big, edges, edgeBigNiche, eg, 1, 1, nPolysets, polysets, nWater, water, nParts, parts, -eg->x * 6, -eg->y * 6, -eg->x * 6,
                           -eg->y * 6, world);
        doBigUnitPlacement(big, edges, edgeBigOutercorn, eg, 2, 2, nPolysets, polysets, nWater, water, nParts, parts, -eg->x * 6 - 4, -eg->y * 6,
                           -eg->x * 6 - 4, -eg->y * 6, world);
        doBigUnitPlacement(big, edges, edgeLong, eg, 3, 4, nPolysets, polysets, nWater, water, nParts, parts, -eg->x * 6 - 4, -eg->y * 6 - 4,
                           -eg->x * 6 - 4, -eg->y * 6 - 2, world);
        break;
    }
    case 2: {
        EdgingGeneral *eg = mgrg->edging;
        doBigUnitPlacement(big, edges, edgeBigCorner, eg, 32, 32, nPolysets, polysets, nWater, water, nParts, parts, -eg->cornerX * 6,
                           -eg->cornerY * 6 - 4, -eg->cornerX * 6, -eg->cornerY * 6 - 4, world);
    }
    case 1: {
        EdgingGeneral *eg = mgrg->edging;
        for (i = 1; i < (mgg->x1 - mgg->x0) * 6 + 23; i++) {
            for (j = 1; j < (mgg->y1 - mgg->y0) * 6 + 23; j++) {
                if (edges[i][j] & 4)
                    continue;
                int mask = (edges[i - 1][j + 1] & 6) == 4 ? 1 : 0;
                mask = withBit(mask, (edges[i + 1][j + 1] & 6) == 4, 2);
                mask = withBit(mask, (edges[i + 1][j - 1] & 6) == 4, 4);
                mask = withBit(mask, (edges[i - 1][j - 1] & 6) == 4, 8);
                mask = withBit(mask, (edges[i][j + 1] & 6) == 4, 0x10);
                mask = withBit(mask, (edges[i + 1][j] & 6) == 4, 0x20);
                mask = withBit(mask, (edges[i][j - 1] & 6) == 4, 0x40);
                mask = withBit(mask, (edges[i - 1][j] & 6) == 4, 0x80);
                if (mask) {
                    int piece = edgearray[mask];
                    int pick = edgebpp[piece >> 4];
                    pick = (int)(pick * eRandFloat());
                    int rot;
                    for (rot = 0; rot < 4; rot++) {
                        if (piece & edgerotis[rot]) {
                            if (pick-- == 0)
                                break;
                        }
                    }
                    int set = piece & 0xF;
                    if (eRand() & 1)
                        set += 16;
                    edges[i][j] |= 0x17;
                    copyPicture(j, i, &pictures[mgrg->items[eg->tile].map[0][0].mapTiles][edgingoffsetsy[set]][edgingoffsetsx[set]], rot);
                    for (k = 0; k < eg->entries[set].count; k++) {
                        if (nPolysets == 0x5000)
                            FAIL();
                        polysets[nPolysets] = ((PolysetHeader *)(WorldEntry *)world->entries)[eg->entries[set].list[k]];
                        deprerotate(&polysets[nPolysets]);
                        int dx = (-eg->x * 6 - edgeoffsx[set]) * 30;
                        int dy = (-eg->y * 6 + edgeoffsy[set]) * 30 - 150;
                        translate(&polysets[nPolysets], dx, dy, 0);
                        rotate(&polysets[nPolysets], rot, 1, 1);
                        translate(&polysets[nPolysets], (i + mgg->x0 * 6) * 30 - 360, (j + mgg->y0 * 6) * 30 - 360, 0);
                        if (polysets[nPolysets].lightFlags & 0x80) {
                            if (nWater == 0x2000)
                                FAIL();
                            doWatertile((WaterPolysetData *)(ParticleEmitterData *)polysets[nPolysets].emitter, &water[nWater], rot);
                            polysets[nPolysets].emitter = EMITTER_NUMBER(nWater);
                            polysets[nPolysets].dirFlags &= ~0x10000;
                            polysets[nPolysets].dirFlags &= ~0x20000;
                            polysets[nPolysets].dirFlags &= ~0x40000;
                            nWater++;
                            if (!(polysets[nPolysets].lightFlags & 8)) {
                                big[i][j] = nPolysets;
                                edges[i][j] |= 8;
                            }
                        }
                        prerotate(&polysets[nPolysets]);
                        fixboundbox(&polysets[nPolysets]);
                        ((WorldEntry *)&polysets[nPolysets])->page = ((WorldEntry *)&polysets[nPolysets])->page * 4 + rot;
                        nPolysets++;
                    }
                    for (k = 0; k < eg->parts[set].count; k++) {
                        if (nParts == 0x2000)
                            FAIL();
                        parts[nParts] = world->polysets[eg->parts[set].list[k]];
                        int dx = (edgeoffsx[set] - -eg->x * 6) * 120;
                        int dy = (5 - (-eg->y * 6 + edgeoffsy[set])) * 120;
                        parts[nParts].posX -= dx;
                        parts[nParts].posY -= dy;
                        parts[nParts].minX -= dx;
                        parts[nParts].minY -= dy;
                        parts[nParts].maxX -= dx;
                        parts[nParts].maxY -= dy;
                        switch (rot) {
                        case 0:
                            break;
                        case 1:
                            swap(parts[nParts].cosine, parts[nParts].sine);
                            parts[nParts].cosine *= -1;
                            swap(parts[nParts].posX, parts[nParts].posY);
                            swap(parts[nParts].minX, parts[nParts].minY);
                            swap(parts[nParts].maxX, parts[nParts].maxY);
                            parts[nParts].posX = 120 - parts[nParts].posX;
                            parts[nParts].minX = 120 - parts[nParts].minX;
                            parts[nParts].maxX = 120 - parts[nParts].maxX;
                            break;
                        case 2:
                            parts[nParts].cosine *= -1;
                            parts[nParts].sine *= -1;
                            parts[nParts].posX = 120 - parts[nParts].posX;
                            parts[nParts].minX = 120 - parts[nParts].minX;
                            parts[nParts].maxX = 120 - parts[nParts].maxX;
                            parts[nParts].posY = 120 - parts[nParts].posY;
                            parts[nParts].minY = 120 - parts[nParts].minY;
                            parts[nParts].maxY = 120 - parts[nParts].maxY;
                            break;
                        case 3:
                            swap(parts[nParts].cosine, parts[nParts].sine);
                            parts[nParts].sine *= -1;
                            swap(parts[nParts].posX, parts[nParts].posY);
                            swap(parts[nParts].minX, parts[nParts].minY);
                            swap(parts[nParts].maxX, parts[nParts].maxY);
                            parts[nParts].posY = 120 - parts[nParts].posY;
                            parts[nParts].minY = 120 - parts[nParts].minY;
                            parts[nParts].maxY = 120 - parts[nParts].maxY;
                            break;
                        }
                        int mx = (i + mgg->x0 * 6) * 120 - 1440;
                        int my = (j + mgg->y0 * 6) * 120 - 1440;
                        parts[nParts].posX += mx;
                        parts[nParts].posY += my;
                        parts[nParts].minX += mx;
                        parts[nParts].minY += my;
                        parts[nParts].maxX += mx;
                        parts[nParts].maxY += my;
                        if (parts[nParts].minX > parts[nParts].maxX)
                            swap(parts[nParts].minX, parts[nParts].maxX);
                        if (parts[nParts].minY > parts[nParts].maxY)
                            swap(parts[nParts].minY, parts[nParts].maxY);
                        nParts++;
                    }
                }
            }
        }
        break;
    }
    }
    CHECK_STACK(1975);
    CHECK_HEAP(1976);
    for (int x = 0; x < (mgg->x1 - mgg->x0) * 6 + 24; x++) {
        for (int y = 0; y < (mgg->y1 - mgg->y0) * 6 + 24; y++) {
            if (edges[x][y] & 0x10)
                edges[x][y] &= ~0x12;
        }
    }
    if (mgrg->theme) {
        EdgingGeneral *eg = mgrg->edging;
        texAddAlwaysLoadedPage(eg->page);
        texAddAlwaysLoadedPage(eg->page + 1);
        texAddAlwaysLoadedPage(eg->page + 2);
        texAddAlwaysLoadedPage(eg->page + 3);
        if (eg->page2) {
            texAddAlwaysLoadedPage(eg->page2);
            texAddAlwaysLoadedPage(eg->page2 + 1);
            texAddAlwaysLoadedPage(eg->page2 + 2);
            texAddAlwaysLoadedPage(eg->page2 + 3);
        }
        for (int k = 0; k < 3; k++)
            makeLayer(big, edges, eg, nPolysets, polysets, nWater, water, nParts, parts, world);
        if (strcmp(LEVEL, "lava2") == 0) {
            for (int k = 0; k < 2; k++)
                makeLayer(big, edges, mgrg->edging, nPolysets, polysets, nWater, water, nParts, parts, world);
        }
    }

    // the neighbours of the water squares
    for (i = 0; i < nWater; i++) {
        water[i].up = -1;
        water[i].down = -1;
        water[i].left = -1;
        water[i].right = -1;
    }
    for (i = 0; i < cellsX; i++) {
        for (j = 0; j < cellsY; j++) {
            if (edges[i][j] & 8) {
                WaterPolysetData *d = &water[FILE_OFFSET(polysets[big[i][j]].emitter)];
                if (i != 0)
                    d->up = atLeastNone(big[i - 1][j]);
                else
                    d->up = -1;
                if (j != 0)
                    d->left = atLeastNone(big[i][j - 1]);
                else
                    d->left = -1;
                if (i != cellsX - 1)
                    d->down = atLeastNone(big[i + 1][j]);
                else
                    d->down = -1;
                if (j != cellsY - 1)
                    d->right = atLeastNone(big[i][j + 1]);
                else
                    d->right = -1;
                bool waterOnly = (d->up == -1 || polysets[d->up].lightFlags & 0x80) && (d->down == -1 || polysets[d->down].lightFlags & 0x80) &&
                                 (d->left == -1 || polysets[d->left].lightFlags & 0x80) && (d->right == -1 || polysets[d->right].lightFlags & 0x80);     // not used
            }
        }
    }
    CHECK_HEAP(2126);
    CHECK_STACK(2127);

    // the collision grid
    {
        int minX = 1000000;
        int maxX = -1000000;
        int minY = 1000000;
        int maxY = -1000000;
        CHECK_STACK(2130);
        for (i = 0; i < nParts; i++) {
            if (parts[i].minX < minX)
                minX = parts[i].minX;
            if (parts[i].maxX > maxX)
                maxX = parts[i].maxX;
            if (parts[i].minY < minY)
                minY = parts[i].minY;
            if (parts[i].maxY > maxY)
                maxY = parts[i].maxY;
        }
        minX = (int)floor(minX * (1.0 / 160.0));
        maxX = (int)ceil(maxX * (1.0 / 160.0));
        minY = (int)floor(minY * (1.0 / 160.0));
        maxY = (int)ceil(maxY * (1.0 / 160.0));
        int gridW = maxX - minX;
        int gridH = maxY - minY;
        world->gridX = minX;
        world->gridY = minY;
        world->gridW = gridW;
        world->gridH = gridH;
        nPartLists = gridW * gridH * 2;
        CHECK_STACK(2160);
        world->gridCells = (FILE_POINTER(short) *)partLists;
        for (int x = 0; x < gridW; x++) {
            int x0 = (minX + x) * 160;
            int x1 = x0 + 160;
            for (int y = 0; y < gridH; y++) {
                int y0 = (minY + y) * 160;
                int y1 = y0 + 160;
                world->gridCells[y * gridW + x] = LIST_NUMBER(nPartLists);
                for (i = 0; i < nParts; i++) {
                    if (parts[i].minX <= x1 && parts[i].maxX >= x0 && parts[i].minY <= y1 && parts[i].maxY >= y0) {
                        if (nPartLists > 0xFFFF)
                            FAIL();
                        partLists[nPartLists++] = i;
                    }
                }
                if (nPartLists > 0xFFFF)
                    FAIL();
                partLists[nPartLists++] = -1;
            }
        }
        CHECK_STACK(2196);
        if (megatileKDTreeGenerate(w->polysets, w->nPolysets, w->tree, &w->nTree, w->treeWork, 0x8000, w->boxes, w->marks))
            FAIL();

        // the finished world moves to memory of its own
        int polysetBytes = w->nPolysets * sizeof(PolysetHeader);
        int partBytes = w->nParts * sizeof(collisionPart);
        int listBytes = w->nPartLists * sizeof(short);
        int waterBytes = w->nWater * sizeof(WaterPolysetData);
        int treeBytes = w->nTree * sizeof(short);
        int lightBytes = w->nLights * sizeof(TileLight);
        polysetBytes = (polysetBytes + 15) & ~15;
        partBytes = (partBytes + 15) & ~15;
        listBytes = (listBytes + 15) & ~15;
        waterBytes = (waterBytes + 15) & ~15;
        treeBytes = (treeBytes + 15) & ~15;
        lightBytes = (lightBytes + 15) & ~15;
        int bytes = polysetBytes + partBytes + listBytes + waterBytes + treeBytes + lightBytes;
        CHECK_HEAP(2237);
        CHECK_STACK(2238);
        int most = 0;
        for (int y = 1; y < 99; y++) {
            for (int x = 1; x < 99; x++) {
                int blocks = getSegmentBlocks(world, x - 1, y - 1) + getSegmentBlocks(world, x - 1, y) + getSegmentBlocks(world, x - 1, y + 1) + getSegmentBlocks(world, x, y - 1) + getSegmentBlocks(world, x, y) + getSegmentBlocks(world, x, y + 1) + getSegmentBlocks(world, x + 1, y - 1) + getSegmentBlocks(world, x + 1, y) + getSegmentBlocks(world, x + 1, y + 1);
                if (most < blocks)
                    most = blocks;
            }
        }
        if (megatile_ramkmax << 10 < (most << 17) + bytes) {
            memruns++;
            if (canRetry)
                FAIL();
            else
                megatile_ramkmax = 0x8000;
        }
        mt_dyndat = (char *)memAlloc(bytes, "megatile output");
        int partsAt = polysetBytes;
        int listsAt = partsAt + partBytes;
        int waterAt = listsAt + listBytes;
        int treeAt = waterAt + waterBytes;
        int lightsAt = treeAt + treeBytes;
        memcpy(mt_dyndat, w->polysets, polysetBytes);
        memcpy(mt_dyndat + partsAt, w->parts, partBytes);
        memcpy(mt_dyndat + listsAt, w->partLists, listBytes);
        memcpy(mt_dyndat + waterAt, w->water, waterBytes);
        memcpy(mt_dyndat + treeAt, w->tree, treeBytes);
        memcpy(mt_dyndat + lightsAt, w->lights, lightBytes);
        world->entries = (WorldEntry *)mt_dyndat;
        world->numEntries = w->nPolysets;
        world->polysets = (collisionPart *)(mt_dyndat + partsAt);
        world->gridCells = (FILE_POINTER(short) *)(mt_dyndat + listsAt);
        world->tree = (short *)(mt_dyndat + treeAt);
        world->numPolysets = w->nParts;
        world->numDoors = w->nLights;
        world->doors = (WorldDoor *)(mt_dyndat + lightsAt);
        CHECK_STACK(2327);
        for (int k = 0; k < w->nPolysets; k++) {
            if (world->entries[k].flags & 0x80)
                world->entries[k].data = (WorldEntryData *)&((WaterPolysetData *)(mt_dyndat + waterAt))[FILE_OFFSET(world->entries[k].data)];
        }
        for (int x = 0; x < gridW; x++) {
            for (int y = 0; y < gridH; y++)
                world->gridCells[y * gridW + x] = (short *)(FILE_POINTER(short) *)world->gridCells + FILE_OFFSET(world->gridCells[y * gridW + x]);
        }
        CHECK_HEAP(2345);
        CHECK_STACK(2346);
    }
    memDumpHeap();

    // what the map screen knows of the tiles
    {
        int n = 0;
        for (int k = 0; k < 32; k++) {
            if (mgg->used[k]) {
                mt_tiledata[n].cellX = mgg->inst[k].mega->tile->f5A;
                mt_tiledata[n].cellY = mgg->inst[k].mega->tile->f5C;
                mt_tiledata[n].orient = mgg->inst[k].mega->orient;
                mt_tiledata[n].height = mgg->inst[k].mega->getHeight();
                mt_tiledata[n].tileHeight = mgg->inst[k].mega->tile->height;
                mt_tiledata[n].width = mgg->inst[k].mega->getWidth();
                mt_tiledata[n].tileWidth = mgg->inst[k].mega->tile->width;
                mt_tiledata[n].x = mgg->inst[k].x;
                mt_tiledata[n].y = mgg->inst[k].y;
                mt_tiledata[n].z = mgg->inst[k].a;
                n++;
            }
        }
        for (; n < 32; n++)
            mt_tiledata[n].orient = -1;
    }

    // the outline of the lava
    switch (mgrg->outline) {
    case 0:
        break;
    case 1: {
        int n = 0;
        for (int x0 = 0; x0 < cellsX; x0++) {
            for (int y0 = 0; y0 < cellsY; y0++) {
                if (edges[x0][y0] & 1) {
                    int seen[4];
                    float fromX = x0;
                    float fromY = y0;
                    float toX = 0.0f;
                    float toY = 0.0f;
                    memset(seen, 0, sizeof(seen));
                    int turned = 0;
                    int x = x0;
                    int y = y0;
                    int dir = 1;
                    do {
                        if (x == x0 && y == y0)
                            seen[dir] = 1;
                        int next = dir + 1;
                        next %= 4;
                        if (edges[x + mt_dx[next]][y + mt_dy[next]] & 1) {
                            turned = 1;
                            toX = x - mt_dx[dir] * 0.25 + mt_dx[next] * 0.25;
                            toY = y - mt_dy[dir] * 0.25 + mt_dy[next] * 0.25;
                            x += mt_dx[next];
                            y += mt_dy[next];
                            dir = next;
                        } else if (edges[x + mt_dx[dir]][y + mt_dy[dir]] & 1) {
                            x += mt_dx[dir];
                            y += mt_dy[dir];
                        } else {
                            toX = x + mt_dx[dir] * 0.25 + mt_dx[next] * 0.25;
                            toY = y + mt_dy[dir] * 0.25 + mt_dy[next] * 0.25;
                            turned = 1;
                            dir += 3;
                            dir %= 4;
                        }
                        if (turned) {
                            mt_ebx[n] = fromX + 0.5f;
                            mt_eby[n] = fromY + 0.5f;
                            n++;
                            fromX = toX;
                            fromY = toY;
                            turned = 0;
                        }
                    } while (x != x0 || y != y0 || !seen[dir]);
                    if (edges[x0][y0] & 1) {
                        edges[x0][y0] &= ~1;
                        for (int k = 0; k < 4; k++)
                            floodclear(edges, x0 + mt_dx[k], y0 + mt_dy[k]);
                    }
                    mt_ebx[n] = x0 + 0.5f;
                    mt_eby[n] = y0 + 0.5f;
                    n++;
                    mt_ebx[n] = -1.0f;
                    mt_eby[n] = -1.0f;
                    n++;
                }
            }
        }
        mt_ebx[n] = -2.0f;
        mt_eby[n] = -2.0f;
        break;
    }
    }
    dumpSeeds();
    CHECK_STACK(2459);
    textureReleaseCacheBuffer();
    mgg = 0;
}
