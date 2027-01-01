// The game's side of the level test.
#include "../../src/main/resource.h"
#define scePrintf scePrintfOfMem          // the two headers disagree on what it returns
#include "../../src/main/mem.h"
#undef scePrintf
#include "leveltest.h"

extern "C" char *strcat(char *, const char *);

extern char gameHeap[];
extern int gameHeapSize;
void memInit(void *base, int size);
void memFree(void *p);
void memScrambleFree();
void blockAllocInit();
void listInit();
void cdInit();
void textureAllocateCacheBuffer();
struct _worldHeader;
int worldInitWorld(_worldHeader *w);
extern _worldHeader *world;
extern char engineCurrentLevelName[];
extern unsigned int syncRandState;

extern "C" void startLevels()
{
    memInit(gameHeap, gameHeapSize);
    cdInit();
    blockAllocInit();
    listInit();
    textureAllocateCacheBuffer();
}

extern char levelName[];
#include "../../src/main/levelseed.h"
extern LevelSeed levelSeeds[];
struct LevelInfo {              // as in drawcharactercallback.cpp
    char *name;
    float a, b;
    int c;
    float d, e, f;
    int g, h, i;
    float j;
    int k;
    short l[4];
    unsigned short m;
};
extern LevelInfo levelInfo[] asm("list.1073");
extern "C" const char *levelInTable(int number) { return levelInfo[number].name; }
extern int megatile_ramkmax;
extern "C" int levelMemory(int number) { return levelInfo[number].c; }

static char *held;
extern char *mt_dyndat;

// The members of a .GOB: a name, its place and its size.
struct Member {
    char name[32];
    int offset, size;
};

extern "C" unsigned char *setUpWorld(const char *level, const char *entrance, int memory, int *size, int *result, unsigned random)
{
    char name[64];
    strcpy(name, level);
    strcat(name, ".gob");
    int lsn, length;
    if (!cdDirectoryLookup(name, &lsn, &length, 0))
        return 0;
    held = (char *)memAlloc((length + 0x7FF) & ~0x7FF, (char *)"gob");
    cdLoad(name, held, 0, 0);
    for (Member *m = (Member *)held; m->name[0]; m++) {
        LumpHeader *h = (LumpHeader *)(held + m->offset);
        lumpInitNamesInline(h);
        for (int i = 0; i < h->count; i++) {
            char *n = h->entries[i].name;
            if (!strcmp(n + strlen(n) - 6, ".world")) {
                strcpy(engineCurrentLevelName, level);
                strcpy(levelName + 0x51, level);
                strcpy(levelName + 0xA1, entrance);
                levelName[0xF1] = -1;
                megatile_ramkmax = memory;
                if (mt_dyndat)
                    memFree(mt_dyndat);
                mt_dyndat = 0;
                memScrambleFree();              // free memory looks as it does on the PS2 at the start: what nobody writes is the same there
                memset(levelSeeds, 0, 128 * sizeof(LevelSeed));
                syncRandState = random;
                char *w = (char *)h + FILE_OFFSET(h->entries[i].offset);
                world = (_worldHeader *)w;
                *size = h->entries[i].size;
                *result = worldInitWorld((_worldHeader *)w);
                return (unsigned char *)w;
            }
        }
    }
    return 0;
}
extern "C" unsigned worldRandom() { return syncRandState; }
// What the generator of random levels made: a block of the heap of its own.
extern char *mt_dyndat;
extern "C" unsigned char *generated(int *size)
{
    if (!mt_dyndat)
        return 0;
    *size = ((MemNode *)(mt_dyndat - MEM_HEADER))->size;
    return (unsigned char *)mt_dyndat;
}
extern "C" void dropWorld() { memFree(held); }
