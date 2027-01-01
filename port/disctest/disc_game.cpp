// The game's side of the disc test: its own memory and file functions.
#include "../../src/main/resource.h"
#define scePrintf scePrintfOfMem          // the two headers disagree on what it returns
#include "../../src/main/mem.h"
#undef scePrintf
#include "disctest.h"

extern char gameHeap[];
extern int gameHeapSize;
void memInit(void *base, int size);
void memFree(void *p);
void blockAllocInit();
void *blockAlloc(int size);
void blockFree(void *p);
int blockGetNmFree();
void listInit();
void cdInit();

extern "C" void startGame()
{
    memInit(gameHeap, gameHeapSize);
    cdInit();
    blockAllocInit();
    listInit();
}

extern "C" int fileSize(const char *name)
{
    int lsn, size;
    return cdDirectoryLookup((char *)name, &lsn, &size, 0) ? size : -1;
}
extern "C" unsigned char *loadFile(const char *name, int size, int offset)
{
    unsigned char *data = (unsigned char *)memAlloc((size + 0x7FF) & ~0x7FF, (char *)name);
    cdLoad((char *)name, data, size, offset);
    return data;
}
extern "C" void freeFile(unsigned char *data) { memFree(data); }

// The names come with the version behind them, as on the disc.
extern "C" int fileCount(int layer)
{
    if (layer && !layer1Dir.count)
        cdDirectoryLookup((char *)"nothing", 0, 0, 0);          // makes it read the other layer's directory
    return (layer ? layer1Dir : layer0Dir).count;
}
extern "C" const char *fileName(int layer, int number) { return (layer ? layer1Dir : layer0Dir).entries[number].name; }

extern "C" int loadLump(const char *name, LumpPart *parts, int most)
{
    int lsn, size;
    if (!cdDirectoryLookup((char *)name, &lsn, &size, 0))
        return -1;
    LumpHeader *h = (LumpHeader *)memAlloc((size + 0x7FF) & ~0x7FF, (char *)name);
    cdLoad((char *)name, h, 0, 0);
    int count = h->count;
    lumpInitNamesInline(h);
    for (int i = 0; i < count && i < most; i++) {
        char *n = h->entries[i].name;
        LumpEntry *e = lumpSearch(h, n);                        // the game's own search must come back to the same entry
        parts[i].name = strdup(e == &h->entries[i] || (e && !strcmp(e->name, n)) ? n : "(not found)");
        parts[i].offset = FILE_OFFSET(h->entries[i].offset);
        parts[i].size = h->entries[i].size;
    }
    memFree(h);
    return count;
}

extern "C" int heapFree() { return MEM_FreeHeap; }
extern "C" int heapBlocks()
{
    int n = 0;
    MemNode *p = startNode;
    do
        n++, p = p->next;
    while (p != startNode);
    return n;
}
extern "C" void *take(int size) { return memAlloc(size, (char *)"test"); }
extern "C" void give(void *p) { memFree(p); }

extern "C" int poolTest()
{
    static const int sizes[] = {8, 384, 768, 769, 2560, 2561, 6000};
    int before = blockGetNmFree();
    void *p[7];
    for (int i = 0; i < 7; i++) {
        p[i] = blockAlloc(sizes[i]);
        if (!p[i])
            return 1 + i;
        for (int k = 0; k < sizes[i]; k++)
            if (((char *)p[i])[k])
                return 10 + i;
        memset(p[i], 0x55 + i, sizes[i]);
    }
    for (int i = 0; i < 7; i++)
        for (int k = 0; k < sizes[i]; k++)
            if (((unsigned char *)p[i])[k] != 0x55 + i)
                return 20 + i;
    if (blockGetNmFree() != before - 7)
        return 30;
    for (int i = 0; i < 7; i++)
        blockFree(p[i]);
    return blockGetNmFree() == before ? 0 : 31;
}
