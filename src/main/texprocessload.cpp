// texProcessLoad (unit main/textureDrawBorder): loads the texture pages of the level around the camera.
#include "light.h"          // Point3
#include "texture.h"

extern _worldHeader *world;
extern Point3 worldViewCenter;
extern short texmapstart;               // first cell of the level's grid of texture pages
extern short texmapend;                 // last cell
extern short texmap[0xC80];             // texture page of each grid cell (100 cells per row)
extern char loadInProgress;             // the step: 0 look for a page, 3 and 2 on the way out of the old ones, 1 loading
extern char texturesAreLoading;
extern char loadCompleteFlag;           // set when the segment has been read
extern signed char loadSlot;            // the slot of texturePageLoc being loaded
extern short loadPage;                  // the page being loaded
extern int loadSegmentsLoaded;
extern signed char loadKillList[];      // the slots whose pages go
extern int loadKillListSize;
extern char segmentUsed[256];
extern unsigned char texturePageSegLoc[PAGE_SLOTS][128];    // the segments (0x20000 bytes each) of every slot, ended by 0xFF
extern int texturePageBlock[PAGE_SLOTS];        // the page in each slot, or -1
extern char engineCurrentLevelName[];
extern int decompressThreadid;
extern volatile int decodeQHead;
extern volatile int decodeQTail;
extern _texture *volatile texDecodeStarted;
extern UncompEntry uncompMap[UNPACKED_PAGES];
extern const char D_00484100[];         // "%s.tex"
extern "C" float floorf(float);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern "C" int sprintf(char *, const char *, ...);
extern "C" int TerminateThread(int thread);
extern "C" int StartThread(int thread, void *arg);
int cdIsBusy();
int cdIsBusyStreamingNonwithstanding();
void cdStartStream(char *name, int offset);
void cdEndStream();
void cdStreamLoadAsync(char *to, char *done, int size);
void dumpMem(void *p, int size);
void textureFreeTexture(_texture *t);
void textureInitTexture(_worldHeader *w, _texture *t, unsigned char *map, char *page);

// The texture page of a cell of the level's grid, or -1.
static inline int pageAt(int n)
{
    if (n < texmapstart)
        return -1;
    if (n > texmapend)
        return -1;
    n = texmap[n - texmapstart];
    if (n < world->firstPage || n > world->lastPage)
        return -1;
    return n;
}

#ifdef FAYDARK_PC
char *texturePageLoc[PAGE_SLOTS];
unsigned char texturePageSegLoc[PAGE_SLOTS][128];
int texturePageBlock[PAGE_SLOTS];
signed char loadKillList[LEVEL_PAGES];
bool hostOn();                          // port/platform/host.cpp

// The PS2 takes one step in a picture, as its disc is slow: a page comes in pieces of 128 KB, and a part of the level that comes into sight can stay empty for seconds.
extern bool hostHasTime(int of, int thousandths);       // port/platform/host.cpp; false for tests, which count pictures
void cdProcess();
static void loadStep(int page);
void texProcessLoad(int page)
{
    // Where an old page has to go, its steps keep their pictures: the last ones still draw with it.
    do
        loadStep(page);
    while (world && (loadInProgress || texturesAreLoading) && !loadKillListSize && hostHasTime(0, 3) && (cdProcess(), true));
}
static void loadStep(int page)
#else
void texProcessLoad(int page)
#endif
{
    if (!world)
        return;
    static char reallyLoad;             // the page has data in the file
    Point3 at = worldViewCenter;
    switch (loadInProgress) {
    case 0: {
        if (cdIsBusy())
            return;
        int gx = (int)floorf(at.x / world->segmentSize) + 50;
        int gy = (int)floorf(at.y / world->segmentSize) + 50;
        int want[LEVEL_PAGES];
        memset(want, 0, sizeof(want));
        int across = 3, left = gx - 1, top = gy - 1;        // the cells around the view: three by three
#ifdef FAYDARK_PC
        if (hostOn())                   // seven by seven: from the greatest distance the corners of a wide picture show what is three cells away
            across = 7, left -= 2, top -= 2;
#endif
        if (page == -1) {
            for (int j = 0; j < across; j++) {
                for (int i = 0; i < across; i++)
                    want[j * across + i] = pageAt((top + j) * 100 + left + i);
            }
        } else
            want[0] = page;
        char used[LEVEL_PAGES];
        memset(used, 0, sizeof(used));
        for (int i = 0; i < LEVEL_PAGES; i++) {
            if (texturePageBlock[i] == -1)
                continue;
            int k;
            for (k = 0; k < LEVEL_PAGES; k++) {
                if (texturePageBlock[i] == want[k])
                    break;
            }
            if (k < LEVEL_PAGES)
                used[i] = 1;
        }
        int best = -1;
        float nearest = 1e10f;
        for (int i = 0; i < LEVEL_PAGES; i++) {
            int p = want[i];
            int k;
            for (k = 0; k < LEVEL_PAGES; k++) {
                if (p == texturePageBlock[k])
                    break;
            }
            if (k < LEVEL_PAGES)
                continue;
            if (p < world->firstPage || p > world->lastPage)
                continue;
            if (world->pages[p - world->firstPage].size == 0)
                continue;
            float d;
            if (i < LEVEL_PAGES) {
                float x = (left + i % across - 50 + 0.5f) * world->segmentSize - at.x;
#ifdef FAYDARK_PC
                float y = ((hostOn() ? top : left) + i / across - 50 + 0.5f) * world->segmentSize - at.y;
#else
                float y = (left + i / across - 50 + 0.5f) * world->segmentSize - at.y;
#endif
                d = x * x + y * y;
            } else
                d = 0.0f;
            if (d < nearest) {
                nearest = d;
                best = p;
            }
        }
        if (best != -1) {
            int size = world->pages[best - world->firstPage].size;
            int free = 0;
            loadKillListSize = 0;
            for (int i = 0; i < world->segmentBlocks; i++) {
                if (!segmentUsed[i])
                    free++;
            }
            int need = (size + 0x1FFFF) >> 17;
            loadSlot = -1;
            while (free < need || loadSlot == -1) {
                int i;
                for (i = 0; i < LEVEL_PAGES; i++) {
                    if (!used[i])
                        break;
                }
                if (i == LEVEL_PAGES)
                    return;
                used[i] = 1;
                if (texturePageBlock[i] != -1 && texturePageTable[texturePageBlock[i]] != -1) {
                    texturePageTable[texturePageBlock[i]] = -1;
                    loadKillList[loadKillListSize++] = i;
                    free += (world->pages[texturePageBlock[i] - world->firstPage].size + 0x1FFFF) >> 17;
                }
                loadSlot = i;
            }
            if (texDecodeStarted) {
                for (int i = 0; i < UNPACKED_PAGES; i++) {
                    if (uncompMap[i].owner == texDecodeStarted)
                        uncompMap[i].owner = 0;
                }
                texDecodeStarted = 0;
                TerminateThread(decompressThreadid);
                StartThread(decompressThreadid, 0);
            }
            decodeQTail = 0;
            decodeQHead = decodeQTail;
            loadInProgress = 3;
            loadPage = best;
            char name[80];
            sprintf(name, D_00484100, engineCurrentLevelName);

            if (world->pages[best - world->firstPage].offset) {
                reallyLoad = 1;
                cdStartStream(name, world->pages[best - world->firstPage].offset);
            } else
                reallyLoad = 0;
            texturesAreLoading = 1;
        } else
            texturesAreLoading = 0;
        break;
    }
    case 1: {
        if (!loadCompleteFlag)
            return;
        if (cdIsBusyStreamingNonwithstanding())
            return;
        int size = world->pages[loadPage - world->firstPage].size;
        size = (size + 0x7FF) & -0x800;
        int left = size - (loadSegmentsLoaded << 17);
        if (left <= 0) {
            if (reallyLoad)
                cdEndStream();
            texturePageLoc[loadSlot] = (char *)(void *)world->segmentCache + (texturePageSegLoc[loadSlot][0] << 17);
            for (int i = loadSegmentsLoaded; i < 128; i++)
                texturePageSegLoc[loadSlot][i] = 0xFF;
            loadInProgress = 0;
            loadCompleteFlag = 0;
            if (reallyLoad) {
                char *p = texturePageLoc[loadSlot];
                int n = *(int *)p;
                if (n > 16000)
                    dumpMem(p, 0x400);
                _texture *t = (_texture *)(p + 0x40);
                for (int i = 0; i < n; i++)
                    textureInitTexture(world, &t[i], texturePageSegLoc[loadSlot], (char *)(void *)world->segmentCache);
            } else
                *(int *)texturePageLoc[loadSlot] = 0;
            texturePageTable[loadPage] = loadSlot;
            texturePageBlock[loadSlot] = loadPage;
            return;
        }
        int seg = 0;
        while (segmentUsed[seg])
            seg++;
        int part = left > 0x20000 ? 0x20000 : left;
        if (reallyLoad)
            cdStreamLoadAsync((char *)(void *)world->segmentCache + (seg << 17), &loadCompleteFlag, part);
        segmentUsed[seg] = 1;
        texturePageSegLoc[loadSlot][loadSegmentsLoaded++] = seg;
        break;
    }
    case 2:
        for (int i = 0; i < loadKillListSize; i++) {
            int slot = loadKillList[i];
            char *p = texturePageLoc[slot];
            int n = *(int *)p;
            p += 0x40;
            _texture *t = (_texture *)p;
            for (int j = 0; j < n; j++)
                textureFreeTexture(&t[j]);
            for (int k = 0; texturePageSegLoc[slot][k] != 0xFF; k++)
                segmentUsed[texturePageSegLoc[slot][k]] = 0;
            texturePageLoc[slot] = 0;
            texturePageBlock[slot] = -1;
        }
        loadCompleteFlag = 1;
        loadInProgress--;
        loadKillListSize = 0;
        loadSegmentsLoaded = 0;
        break;
    case 3:
        loadInProgress--;
        break;
    }
}
