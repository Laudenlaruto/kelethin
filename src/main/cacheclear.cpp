// Unit main/cacheClear: texture cache helpers.
void textureSmoothBorder(int, int, int, int, int, unsigned int, int, int, int);

void textureDrawBorder(int x, int y, int w, int h, int color, unsigned int flags, char *unused, int a, int b)
{
    textureSmoothBorder(x - 1, y - 4, w + 2, h + 8, color, flags, 2, a, b);
}

unsigned int *skipHuffman(unsigned int *p)
{
    p++;
    while (p[1] != -1) {
        p += 2;
    }
    return p + 2;
}

#define PACKET_BUILDER         // Packet's member functions (light.h)
#include "../ptrint.h"
#include "texture.h"
#include "resource.h"       // memAlloc, memFree
#include "swap.h"
#include "light.h"          // Packet

extern const char D_00463530[];     // "textureCacheBuffer"
extern void *uncompCacheAlloc;
extern char *uncompCacheBuffer;
extern char *uncompCache;

// Gets the buffer the textures are decompressed into (0x500100 bytes, 128-byte aligned; the cache starts 0x70 into it).
void textureAllocateCacheBuffer(void)
{
    if (uncompCacheAlloc)
        memFree(uncompCacheAlloc);
    char *p = (char *)memAlloc((UNPACKED_PAGES << 12) + 0x100, (char *)D_00463530);
    uncompCacheAlloc = p;
    uncompCacheBuffer = (char *)(((ptrint)p + 0x7F) & -0x80);
    uncompCache = uncompCacheBuffer + 0x70;
}

struct DecodeRequest {
    _texture *tex;              // 0x00
    int arg;                    // 0x04
};

// The decode ring is shared with the decompression thread (texDecompressThread takes from the tail): its indices
// and texDecodeStarted are volatile in the original (retail re-reads them; config/volatile_globals.txt).
extern volatile int decodeQHead;
extern volatile int decodeQTail;
extern volatile DecodeRequest decodeQ[64];   // a ring: the decompression thread takes from the tail

// Asks the decompression thread to unpack the texture (dropped when the queue is full).
void texCacheData(_texture *t, int arg)
{
    int next = (decodeQHead + 1) & 0x3F;
    if (next != decodeQTail) {
        decodeQ[decodeQHead].tex = t;
        decodeQ[decodeQHead].arg = arg;
        decodeQHead = next;
    }
}

extern _texture *volatile texDecodeStarted;
extern int drawFrameNm;
extern int decompressThreadid;
extern int texLastDecompressionTime;
extern "C" int WakeupThread(int thread);

// Wakes the decompression thread and records how long (in timer ticks) that took.
void texProcessDecompress(void)
{
    int start = *(volatile int *)DEVICE(0x10000000);     // PC64: the EE's timer 0
    if (texDecodeStarted)
        texDecodeStarted->drawFrame = drawFrameNm;
    WakeupThread(decompressThreadid);
    texLastDecompressionTime = *(volatile int *)DEVICE(0x10000000) - start;
}

void _textureDrawFloat(_texture *t, float x, float y, int a, unsigned int color, float sx, float sy);
void _textureDrawColor(_texture *t, int x, int y, int a, unsigned int color);

// The same, with x and y in fractions of the 640 x 224 screen.
void textureDrawFloat(_texture *t, float x, float y, int a, unsigned int color, float sx, float sy)
{
    _textureDrawFloat(t, x * 640.0f * 0.0015625f, y * 224.0f * 0.0044642855f, a, color, sx, sy);
}

void textureDrawColor(_texture *t, int x, int y, int a, unsigned int color)
{
    _textureDrawColor(t, x, y, a, color);
}

extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern char textureUncompBufferLocked;      // 0 free, 1 and 2 on the way to locked, 3 locked
extern UncompEntry uncompMap[UNPACKED_PAGES];
#ifdef FAYDARK_PC
UncompEntry uncompMap[UNPACKED_PAGES];
#endif
extern int uncompSpin;
extern _texture *volatile texDecodeStarted;
extern char needToClearCacheBuffer;

// Takes the decompression buffer for the caller once it is locked (3): forgets which textures lived in it and clears it
// when asked. Returns the buffer, or 0 while it is not locked yet.
char *textureLockCacheBuffer(void)
{
    if (!textureUncompBufferLocked)
        textureUncompBufferLocked = 1;
    if (textureUncompBufferLocked < 3)
        return 0;
    for (int i = 0; i < UNPACKED_PAGES; i++) {
        if (uncompMap[i].owner)
            uncompMap[i].owner->data = 0;
        uncompMap[i].owner = 0;
    }
    uncompSpin = 0;
    texDecodeStarted = 0;
    if (needToClearCacheBuffer) {
        needToClearCacheBuffer = 0;
        memset(uncompCacheBuffer, 0, UNPACKED_PAGES << 12);
    }
    return uncompCacheBuffer;
}

extern unsigned int gsubtracts[32];
extern int gbits[64];

// Prepares the decoding tables from a Huffman code description: the first word is the shortest code length, then pairs
// (code, offset) up to a pair whose offset is -1. Fills gsubtracts (indexed from the longest length down) and gbits
// (the codes, 32 slots padded with 0x7FFFFFFF, each group of four reversed).
void processHuffman(unsigned int *p)
{
    int codes[32];
    gsubtracts[0] = 33 - *p;
    int len = *p++;
    int *c = codes;
    while (p[1] != -1) {
        gsubtracts[32 - len] = *p >> (32 - len);
        *c++ = *p++ >> 2;
        gsubtracts[32 - len] -= *p++;
        len++;
    }
    while (c - codes != 32)
        *c++ = 0x7FFFFFFF;
    int *dst = gbits;
    c = codes;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 4; j++)
            *(dst - j + 3) = c[j];
        dst += 4;
        c += 4;
    }
}

// Walks the page chains of the textures in the buffer (a consistency check) while nothing is being decoded.
void checkDecompCache(void)
{
    if (texDecodeStarted)
        return;
    for (int i = 0; i < UNPACKED_PAGES; i++) {
        if (uncompMap[i].owner) {
            UncompEntry *e = &uncompMap[(uncompMap[i].owner->data - uncompCache) >> 12];
            if (e) {
                UncompEntry *p = e;
                while ((p = p->next) != 0)
                    ;
            }
        }
    }
}

void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags);

// The outline of a rectangle, one pixel thick (with `rounded` the corner pixels are left out).
void boxDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags, int rounded)
{
    if (rounded) {
        rectangleDraw(x1 + 1, y1, x2 - 1, y1 + 1, color, flags);
        rectangleDraw(x1 + 1, y2 - 1, x2 - 1, y2, color, flags);
        rectangleDraw(x1, y1 + 1, x1 + 1, y2 - 1, color, flags);
        rectangleDraw(x2 - 1, y1 + 1, x2, y2 - 1, color, flags);
    } else {
        rectangleDraw(x1, y1, x2, y1 + 1, color, flags);
        rectangleDraw(x1, y2 - 1, x2, y2, color, flags);
        rectangleDraw(x1, y1, x1 + 1, y2, color, flags);
        rectangleDraw(x2 - 1, y1, x2, y2, color, flags);
    }
}

static inline unsigned char texelIndex(unsigned char x, int y) { return x + (y << 4); }
// The place of texel `n` of a swizzled page in the image.
static inline void place8(int n, int &x, int &y)
{
    int page = n >> 6;
    int odd = page & 1;
    int hi = n >> 2;
    x = (hi & 1) | ((hi & 0xC) >> 1) | ((n & 2) << 2);
    unsigned low = ((hi & 2) >> 1) | ((n & 1) << 1);
    x ^= (odd ^ (low >> 1)) << 2;
    y = ((page & 3) << 2) + low;
}

extern unsigned char unscrambleTable[256];

// Builds the table that maps the position of a texel in the swizzled texture memory to its place in the image.
void makeUnscrambleTable(void)
{
    int index = 0;
    for (int i = 0; i < 8; i++) {
        int rowBit = (i & 1) << 1;
        int rowBase = (i << 5) & 0xC0;
        for (int j = 0; j < 8; j++) {
            for (int k = 0; k < 4; k++) {
                int n = rowBase + (((j & 1) | rowBit | ((j & 6) << 1)) << 2) + k;
                int x, y;
                place8(n, x, y);
                unscrambleTable[index++] = texelIndex(x, y);
            }
        }
    }
}

// An address inside a page: the offset's top bits (above bit 17) number the page in `map`, which is where that one went.
#define PAGE_ADDRESS(page, map, offset) \
    ((page) + (((map)[(offset) >> 17] << 17) + ((offset) & 0x1FFFF)))

// The same for a page that was loaded with the level's texture pages: the offsets name a page (renumbered by `map`) and a place in it.
void textureInitTexture(_worldHeader *w, _texture *t, unsigned char *map, char *page)
{
    if (t->drawFrame)
        return;
    t->drawFrame = -1;
    t->f0A = -0x5805;
    int addr = FILE_OFFSET(t->tableAt);
    addr = (map[addr >> 17] << 17) + (addr & 0x1FFFF);
    int *table = (int *)(page + addr);
    int flags = (unsigned short)t->flags;
    t->tableAt = (char *)table;
    if (flags & 1) {
        int off = *table;
        off = (map[*table >> 17] << 17) + (off & 0x1FFFF);
        *(FILE_POINTER(char) *)table = page + off;
        return;
    }
    if (!(flags & 0x100))
        return;
    int total = 0x48;
    signed char *q = (signed char *)table;
    int first = *(int *)q;
    first = (map[*(int *)q >> 17] << 17) + (first & 0x1FFFF);
    *(FILE_POINTER(char) *)q = page + first;
    q += 4;
    while (q[0] != -1) {
        int a = q[0], b = q[1], c = q[2], d = q[3];
        q += 4;
        total += 6 + (((d - b) << 11) + 0x800) * (c - a + 1) / 128;
        for (int i = b; i <= d; i++) {
            for (int j = a; j <= c; j++) {
                *(FILE_POINTER(char) *)q = PAGE_ADDRESS(page, map, *(int *)q);
                q += 4;
            }
        }
    }
    t->size6 = total;
}

// Turns the offsets inside a freshly loaded texture into addresses (once: drawFrame is -1 afterwards) and works
// out the size of its block table in 128-byte units.
void textureInitTexture(_texture *t)
{
    if (t->drawFrame)
        return;
    int *table = (int *)(FILE_OFFSET(t->tableAt) + (ptrint)t);
    t->drawFrame = -1;
    t->f0A = -0x5805;
    int flags = (unsigned short)t->flags;
    t->tableAt = (char *)table;
    if (flags & 1)
        return;
    if (!(flags & 0x100))
        return;
    int total = 0x48;
    signed char *q = (signed char *)table;
    FILE_RELOCATE(*(FILE_POINTER(char) *)q, t);
    q += 4;
    while (q[0] != -1) {
        int a = q[0], b = q[1], c = q[2], d = q[3];
        q += 4;
        total += 6 + (((d - b) << 11) + 0x800) * (c - a + 1) / 128;
        for (int i = b; i <= d; i++) {
            for (int j = a; j <= c; j++) {
                FILE_RELOCATE(*(FILE_POINTER(char) *)q, t);
                q += 4;
            }
        }
    }
    t->size6 = total;
}

extern const char D_00463620[];     // "always loaded page"
extern const char D_00484100[];     // "%s.tex"
extern int nmAlwaysPages;
extern AlwaysLoadedPage alwaysLoadedPage[];
extern _worldHeader *world;
void textureInitTexture(_worldHeader *w, _texture *t, unsigned char *map, char *page);

// Loads the textures the level wants resident from the level's .tex file and prepares them.
void texLoadAlwaysLoadedPages(void)
{
    for (int i = 0; i < nmAlwaysPages; i++) {
        char name[0x70];
        int page = alwaysLoadedPage[i].page;
        int size = world->pages[page - world->firstPage].size;
        size = (size + 0x7FF) & -0x800;
        char *data = (char *)memAlloc(size, (char *)D_00463620);
        alwaysLoadedPage[i].data = data;
        texturePageTable[page] = i + LEVEL_PAGES;
        texturePageLoc[i + LEVEL_PAGES] = data;
        sprintf(name, D_00484100, engineCurrentLevelName);
        cdLoad(name, data, size, world->pages[page - world->firstPage].offset);
        unsigned char map[256];
        for (int j = 0; j < 256; j++)
            map[j] = j;
        int n = *(int *)data;
        _texture *tex = (_texture *)(data + 0x40);
        for (int k = 0; k < n; k++)
            textureInitTexture(world, &tex[k], map, data);
    }
}

extern const char D_004635E8[];     // "Assertion \"%s\" failed in %s:%d  context:%s (%x)\n"
extern const char *context;         // what the game is doing, for the report

// A failed assertion: reports the expression, the place and the context (to all three outputs) and crashes into the
// debugger.
void __assert(const char *file, unsigned int line, const char *expr, int value)
{
    scePrintf(D_004635E8, expr, file, line, context, value);
    scePrintf(D_004635E8, expr, file, line, context, value);
    scePrintf(D_004635E8, expr, file, line, context, value);
    *(int *)0 = 0;
}

extern int cacheHead;
extern int cacheTail;
extern TexCacheEntry cache_006E5D80[16];
extern _texture dummyTex;

// Empties the ring of cached textures: every texture in it is marked as not cached, every slot points at the dummy.
void cacheClear(void)
{
    int i = cacheTail;
    int head = cacheHead;
    cache_006E5D80[i].tex->flag18 = 0;
    while (i != head) {
        i = (i + 1) & 0xF;
        cache_006E5D80[i].tex->flag18 = 0;
    }
    cacheTail = 0;
    cacheHead = 0;
    for (int j = 0; j < 16; j++) {
        cache_006E5D80[j].tex = &dummyTex;
        cache_006E5D80[j].f04 = 0;
        cache_006E5D80[j].f06 = 0;
        cache_006E5D80[j].refs = 0;
    }
}

// decodeQTail, decodeQHead and texDecodeStarted are volatile (shared with the decompression thread): retail re-reads
// decodeQTail for `decodeQHead = decodeQTail` and keeps the texDecodeStarted store after the head store.
extern char texturesAreLoading;
extern char texturesAreDecompressing;
extern char loadInProgress;
extern int decompressThreadid;
extern unsigned char segmentUsed[256];
extern unsigned char texturePageSegLoc[PAGE_SLOTS][128];
extern int texturePageBlock[PAGE_SLOTS];
extern "C" int TerminateThread(int thread);
extern "C" int StartThread(int thread, void *arg);
void textureInternalInit(void);

// Forgets everything loaded: the queues, the always-loaded pages, the decompression buffer's owners and the page tables,
// then restarts the decompression thread.
void textureClear(void)
{
    decodeQTail = 0;
    texturesAreLoading = 0;
    decodeQHead = decodeQTail;
    texturesAreDecompressing = 0;
    for (int i = 0; i < nmAlwaysPages; i++) {
        if (alwaysLoadedPage[i].data) {
            memFree(alwaysLoadedPage[i].data);
            alwaysLoadedPage[i].data = 0;
        }
    }
    for (int i = 0; i < UNPACKED_PAGES; i++) {
        if (uncompMap[i].owner)
            uncompMap[i].owner->data = 0;
        uncompMap[i].owner = 0;
    }
    uncompSpin = 0;
    for (int i = 0; i < 0x9C40; i++)
        texturePageTable[i] = 0xFF;
    for (int i = 0; i < PAGE_SLOTS; i++) {
        texturePageBlock[i] = -1;
        for (int j = 127; j >= 0; j--)
            texturePageSegLoc[i][j] = 0xFF;
    }
    unsigned char *used = segmentUsed;
    used += 255;
    for (int i = 255; i >= 0; i--)
        *used-- = 0;
    decodeQTail = 0;
    decodeQHead = decodeQTail;
    texDecodeStarted = 0;
    TerminateThread(decompressThreadid);
    StartThread(decompressThreadid, 0);
    loadInProgress = 0;
    cacheClear();
    textureInternalInit();
    textureUncompBufferLocked = 0;
}

#include "sdk.h"
extern ThreadParam texdecompress;
extern char decompressStack[];
extern "C" int CreateThread(ThreadParam *param);
extern "C" int StartThread(int thread, void *arg);
// The thread's gp, read in assembly as retail does (tools/fakematch_exceptions.txt).
inline void *getGp()
{
    void *gp;
#ifdef FAYDARK_PC
    gp = 0;                     // PC64: the MIPS global pointer, which no other processor has
#else
    asm volatile("add %0, $0, $28" : "=r"(gp));
#endif
    return gp;
}

void texDecompressThread(void *arg);
void makeUnscrambleTable(void);

// Sets the texture caches up empty: the ring of cached textures, the decompression buffer's owners, the page tables, and
// starts the decompression thread once.
void textureInternalInit(void)
{
    cacheTail = 0;
    cacheHead = 0;
    for (int j = 0; j < 16; j++) {
        cache_006E5D80[j].tex = &dummyTex;
        cache_006E5D80[j].f04 = 0;
        cache_006E5D80[j].f06 = 0;
        cache_006E5D80[j].refs = 0;
    }
    for (int i = UNPACKED_PAGES - 1; i >= 0; i--)
        uncompMap[i].owner = 0;
    uncompSpin = 0;
    for (int i = 0; i < 0x9C40; i++)
        texturePageTable[i] = 0xFF;
    for (int i = 0; i < PAGE_SLOTS; i++) {
        texturePageBlock[i] = -1;
        for (int j = 127; j >= 0; j--)
            texturePageSegLoc[i][j] = 0xFF;
    }
    unsigned char *used = segmentUsed;
    used += 255;
    for (int i = 255; i >= 0; i--)
        *used-- = 0;
    memset(texturePageLoc, 0, sizeof(texturePageLoc));
    makeUnscrambleTable();
    if (!decompressThreadid) {
        texdecompress.entry = texDecompressThread;
        texdecompress.stack = decompressStack;
        texdecompress.stackSize = 0x4000;
        texdecompress.gpReg = getGp();
        texdecompress.initPriority = 6;
        int id = CreateThread(&texdecompress);
        decompressThreadid = id;
        StartThread(id, 0);
    }
}

extern int textureBufferSize;
extern unsigned short textureBufferStartAddress asm("textureBufferStartAddress_0048695C");

// Gives the texture a place in the cache buffer: right after the newest cached texture when it fits, else at the start
// of the buffer. Textures in the way (from the oldest on) are dropped from the ring; one still in use (refs) makes it
// give up and leave the texture uncached.
void textureCacheIn(_texture *t)
{
    int size = t->blockSize;
    if (!size)
        size = 1;
    int start;
    if (cacheHead != cacheTail && textureBufferSize - cache_006E5D80[(cacheHead - 1) & 0xF].f06 >= size) {
        start = cache_006E5D80[(cacheHead - 1) & 0xF].f06;
    } else {
        start = 0;
        while (cache_006E5D80[cacheTail].f04 > cache_006E5D80[(cacheHead - 1) & 0xF].f04) {
            if (cache_006E5D80[cacheTail].refs)
                return;
            cache_006E5D80[cacheTail].tex->flag18 = 0;
            cacheTail = (cacheTail + 1) & 0xF;
        }
    } while (cacheTail != cacheHead && cache_006E5D80[cacheTail].f04 >= start && cache_006E5D80[cacheTail].f04 < start + size) {
        if (cache_006E5D80[cacheTail].refs)
            return;
        cache_006E5D80[cacheTail].tex->flag18 = 0;
        cacheTail = (cacheTail + 1) & 0xF;
    }
    int next = (cacheHead + 1) & 0xF;
    if (next == cacheTail) {
        if (cache_006E5D80[next].refs)
            return;
        cache_006E5D80[next].tex->flag18 = 0;
        cacheTail = (next + 1) & 0xF;
    }
    TexCacheEntry *e = &cache_006E5D80[cacheHead];
    e->f06 = start + size;
    e->f04 = start;
    e->refs = 0;
    e->tex = t;
    t->flag18 = textureBufferStartAddress + start;
    t->cacheIndex = cacheHead;
    cacheHead = next;
}

extern int GLISTSIZE;
extern unsigned long long *glistp;
extern unsigned long long *gstart;
struct _drawRecord;
void drawTexture(Packet &p, _texture *t, int x, int y, int a, int b, int c, int d);
void drawAddToList(void *list, int color, _texture *t, _drawRecord *rec, int mode);

// Queues a textured quad at (x, y) tinted with `color` as a GS packet at the end of the display list.
void _textureDrawColor(_texture *t, int x, int y, int a, unsigned int color)
{
    if (GLISTSIZE - (glistp - gstart) >= 3000) {
        Packet pk;
        unsigned *start = (unsigned *)glistp;
        unsigned *p = start;
        pk.tag = p;
        p = start + 2;
        *p = 0x11000000;                                    // FLUSH
        p = start + 3;
        pk.vif = (int *)p;
        *p = 0x50000000;                                    // DIRECT
        p = start + 4;
        pk.gif = p;
        ((unsigned long *)p)[0] = 0x1000000000008000;       // the GIF tag: registers follow (A+D)
        ((unsigned long *)p)[1] = 0xE;
        p += 4;
        ((unsigned long *)p)[0] = 0;
        ((unsigned long *)p)[1] = GS_TEXFLUSH;
        p += 4;
        ((unsigned long *)p)[0] = 0;
        ((unsigned long *)p)[1] = GS_TEX0;
        p += 4;
        ((unsigned long *)p)[0] = 1;
        ((unsigned long *)p)[1] = GS_TEX1;
        p += 4;
        p[0] = color;
        ((float *)p)[1] = 0.0f;                             // Q
        ((unsigned long *)p)[1] = GS_RGBAQ;
        p += 4;
        ((unsigned long *)p)[0] = 0x44;
        ((unsigned long *)p)[1] = GS_ALPHA;
        p += 4;
        ((unsigned long *)p)[0] = 0x156;
        ((unsigned long *)p)[1] = GS_PRIM;
        p += 4;
        ((unsigned long *)p)[0] = 0x3001D;
        ((unsigned long *)p)[1] = GS_TEST;
        p += 4;
        pk.cur = p;
        drawTexture(pk, t, x, y + 1, 0, 0, t->width, t->height);
        p = pk.cur;
        *(unsigned long *)pk.gif |= (((unsigned long *)p - (unsigned long *)pk.gif) - 2) >> 1;
        *pk.vif |= ((char *)p - (char *)pk.vif - 4) >> 4;
        *(long *)pk.tag = ((((unsigned long *)p - (unsigned long *)pk.tag) - 2) >> 1) | 0x10000000;
        if (((*(long *)pk.tag >> 28) & 7) == 1) {
            *(long *)pk.tag = (*(long *)pk.tag & ~0x70000000) | 0x60000000;
        } else {
            ((unsigned long *)p)[0] = 0x60000000;
            ((unsigned long *)p)[1] = 0;
            p += 4;
            pk.tag = 0;
            pk.cur = p;
        }
        void *list = glistp;
        glistp = (unsigned long long *)p;
        drawAddToList(list, a, t, 0, 1);
    }
}
// Queues the texture as a flat quad at (x, y) with the colour
// word `color` and no dithering: a GS packet at the end of the display list holding the fixed state registers, the
// colour, the rectangle (position in 1/16 pixel steps, the size from the texture) and the closing GIF/VIF sizes.
void textureDrawColorND(_texture *t, int x, int y, int a, unsigned int color)
{
    if (GLISTSIZE - (glistp - gstart) >= 3000) {
        Packet pk(glistp);
        pk.openDma();
        pk.direct(12);
        pk.openGif(0, 1);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEX0, 0);
        pk.setReg(GS_TEX1, 0x61);
        pk.setColor(color);
        pk.setReg(GS_ALPHA, 0x2A);
        pk.setReg(GS_PRIM, 0x156);
        pk.setReg(GS_TEST, 0x3001C);
        x <<= 5;
        y <<= 4;
        x += 0x5800;
        y += 0x7200;
        int w = t->width;
        int h = t->height;
        pk.setReg(GS_UV, 0x40004);
        pk.setReg(GS_XYZ2, x | ((long)y << 16) | (0xA000L << 20));
        pk.setReg(GS_UV, (w * 16 + 4) | ((h * 16 + 4) << 16));
        pk.setReg(GS_XYZ2, (x + w * 32) | ((long)(y + h * 16) << 16) | (0xA000L << 20));
        pk.closeGif();
        pk.closeDma();
        void *list = glistp;
        glistp = (unsigned long long *)pk.cur;
        drawAddToList(list, a, t, 0, 1);
    }
}

// Draws the texture as a quad at the float position (x, y), its size scaled by (u, v), in the colour word `color`.
void _textureDrawFloat(_texture *t, float x, float y, int a, unsigned int color, float u, float v)
{
    if (GLISTSIZE - (glistp - gstart) >= 3000) {
        Packet pk(glistp);
        pk.openDma();
        pk.direct(12);
        pk.openGif(0, 1);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEX0, 0);
        pk.setReg(GS_TEX1, 0x61);
        pk.setColor(color);
        pk.setReg(GS_ALPHA, 0x44);
        pk.setReg(GS_PRIM, 0x156);
        pk.setReg(GS_TEST, 0x3001D);
        x *= 32.0f;
        y *= 16.0f;
        x += 22528.0f;
        y += 29184.0f;
        float x1 = x + (float)(t->width * 32) * u;
        float y1 = y + (float)(t->height * 16) * v;
        pk.setReg(GS_UV, 0x80008);
        pk.setReg(GS_XYZ2, (int)x | ((long)(int)y << 16) | (0xA000L << 20));
        pk.setReg(GS_UV, (t->width * 16) | (t->height * 16 << 16));
        pk.setReg(GS_XYZ2, (int)x1 | ((long)(int)y1 << 16) | (0xA000L << 20));
        pk.closeGif();
        pk.closeDma();
        void *list = glistp;
        glistp = (unsigned long long *)pk.cur;
        drawAddToList(list, a, t, 0, 1);
    }
}

extern int engineScissory1;
extern int engineScissory2;
extern int engineScreenSlide;
extern char supersampleMode;
int engineGetField();

// Draws the texture at (x, y) in `color` as a halo (the
// special blend word `halo`), clipped to the scissor rectangle (x1, y1)-(x2, y2) (screen slide taken off y, doubled
// when supersampling) which is put back to the full screen afterwards.
void textureDrawColorSpecialHalo(_texture *t, int x, int y, int a, unsigned int color, int halo, int x1, int y1, int x2,
                                 int y2)
{
    if (GLISTSIZE - (glistp - gstart) >= 3000) {
        Packet pk(glistp);
        pk.openDma();
        pk.openDirect();
        pk.openGif(0, 1);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEX0, 0);
        pk.setReg(GS_TEX1, 1);
        pk.setColor(0x80808080);
        pk.setReg(GS_ALPHA, 0x48);
        pk.setFogColor(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF);
        pk.setReg(GS_FOG, 0);
        pk.setReg(GS_PRIM, 0x176);
        pk.setDither(0, 3, 0, 3, 2, 1, 2, 1, 0, 3, 0, 3, 2, 1, 2, 1);
        pk.setTest(1, 6, halo, 0, 0, 0, 1, 1);
        y1 -= engineScreenSlide;
        y2 -= engineScreenSlide;
        if (x1 < 0)
            x1 = 0;
        if (y1 < 0)
            y1 = 0;
        if (x2 >= 640)
            x2 = 639;
        if (y2 >= 448)
            y2 = 447;
        pk.setScissor(x1, y1, x2, y2);
        drawTexture(pk, t, x, y, 0, 0, t->width, t->height);
        pk.setDither(5, 7, 5, 7, 1, 3, 1, 3, 5, 7, 5, 7, 1, 3, 1, 3);
        pk.scissor(0, engineScissory1, 0x4FF, engineScissory2);
        pk.closeGif();
        pk.closeDirect();
        pk.closeDma();
        void *list = glistp;
        glistp = (unsigned long long *)pk.cur;
        drawAddToList(list, a, t, 0, 1);
    }
}

// Draws the texture at (x, y) in `color` clipped to the
// scissor rectangle (x1, y1)-(x2, y2), flipped in u and/or v (with a swap of the texel corners) as asked, and puts the
// full-screen scissor back.
void textureDrawSuperColor(_texture *t, int x, int y, int a, unsigned int color, int x1, int y1, int x2, int y2,
                           char flipU, char flipV)
{
    if (GLISTSIZE - (glistp - gstart) >= 3000) {
        Packet pk(glistp);
        y1 -= engineScreenSlide;
        y2 -= engineScreenSlide;
        pk.openDma();
        pk.openDirect();
        pk.openGif(0, 1);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEX0, 0);
        pk.setReg(GS_TEX1, 1);
        pk.setColor(color);
        pk.setReg(GS_ALPHA, 0x44);
        pk.setReg(GS_PRIM, 0x156);
        pk.setReg(GS_TEST, 0x3001D);
if (x1 < 0) x1 = 0; if (y1 < 0) y1 = 0; if (x2 > 640) x2 = 640; if (y2 >= 448) y2 = 447;
        pk.setScissor(x1, y1, x2, y2);
        int u0 = 0, v0 = 0;
        int u1 = t->width;
        int v1 = t->height;
        if (flipU)
            swap(u0, u1);
        if (flipV)
            swap(v0, v1);
        drawTexture(pk, t, x, y, u0, v0, u1, v1);
        pk.scissor(0, engineScissory1, 0x4FF, engineScissory2);
        pk.closeGif();
        pk.closeDirect();
        pk.closeDma();
        void *list = glistp;
        glistp = (unsigned long long *)pk.cur;
        drawAddToList(list, a, t, 0, 1);
    }
}

// The texture of a lump entry (lumpInitNames has made `offset` a pointer).
#define lumpTexture(lump, name) ((_texture *)lumpFind(lump, name)->offset)
extern const char D_00463548[];     // "interfac.lmp"
extern const char D_00463558[];     // "%stopleft.tex"
extern const char D_00463568[];     // "%stopright.tex"
extern const char D_00463578[];     // "%sbotleft.tex"
extern const char D_00463588[];     // "%sbotright.tex"
extern const char D_00463598[];     // "%sleft.tex"
extern const char D_004635A8[];     // "%sright.tex"
extern const char D_004635B8[];     // "%sbot.tex"
extern const char D_004635C8[];     // "%stop.tex"
extern const char D_004635D8[];     // "%scenter.tex"
extern const char D_004840B8[];     // "tile"
extern const char D_004840C0[];     // "btile"
extern const char D_004840C8[];     // "ctile"
extern "C" int sprintf(char *buf, const char *fmt, ...);

// Draws a frame of interface tiles ("tile", "btile" or "ctile" by `kind`) around the rectangle (x, y, w, h): the four corners, the edges repeated along
// the sides and (unless `noCenter`) the centre tile repeated over the inside; `skipEdges` leaves out the corners and edges. Every tile is cut off at the
// rectangle that it belongs to.
void textureSmoothBorder(int x, int y, int w, int h, int a, unsigned int color, int kind, int noCenter, int skipEdges)
{
    if (GLISTSIZE - (glistp - gstart) < 3000)
        return;
    void *lump = lumpLoad((char *)D_00463548);
    const char *style;
    if (kind == 2)
        style = D_004840B8;
    else if (kind == 1)
        style = D_004840C0;
    else
        style = D_004840C8;
    char topleft[64], topright[64], botleft[64], botright[64], bot[64], top[64], left[64], rightName[64], center[64];
    sprintf(topleft, D_00463558, style);
    sprintf(topright, D_00463568, style);
    sprintf(botleft, D_00463578, style);
    sprintf(botright, D_00463588, style);
    sprintf(left, D_00463598, style);
    sprintf(rightName, D_004635A8, style);
    sprintf(bot, D_004635B8, style);
    sprintf(top, D_004635C8, style);
    sprintf(center, D_004635D8, style);
    int c = lumpTexture(lump, topleft)->width;
    int inner = c * 2;
    int tw, th;
    if (!skipEdges) {
        _textureDrawColor(lumpTexture(lump, botleft), x, y + h - c - 1, a, color);
        _textureDrawColor(lumpTexture(lump, botright), x + w - c, y + h - c - 1, a, color);
        _textureDrawColor(lumpTexture(lump, topleft), x, y - 1, a, color);
        _textureDrawColor(lumpTexture(lump, topright), x + w - c, y - 1, a, color);
        for (int i = 0; i < w - inner; i += c) {
            textureDrawSuperColor(lumpTexture(lump, top), x + i + c, y, a, color, x, y, x + w - c, y + h - c, 0, 0);
            textureDrawSuperColor(lumpTexture(lump, bot), x + i + c, y + h - c, a, color, x, y, kind == 2 ? x + w - c + 4 : x + w - c, y + h, 0, 0);
        }
        for (int i = 0; i < h - inner; i += c) {
            textureDrawSuperColor(lumpTexture(lump, left), x, y + i + c, a, color, x, y, x + w, y + h - c, 0, 0);
            textureDrawSuperColor(lumpTexture(lump, rightName), x + w - c, y + i + c, a, color, x, y, x + w, y + h - c, 0, 0);
        }
    }
    _texture *tile = lumpTexture(lump, center);
    tw = tile->width;
    th = tile->height;
    if (!noCenter) {
        if (kind == 2) {
            int dx = c - 25;
            int dy = c - 26;
            for (int j = 0; j <= h - inner + 50; j += th) {
                for (int i = 0; i < w - inner + 52; i += tw)
                    textureDrawSuperColor(tile, x + dx + i, y + dy + j, a, color, x, y, x + w - dx + 1, y + h - dy, 0, 0);
            }
        } else {
            for (int j = 0; j < h - inner; j += th)
                for (int i = 0; i < w - inner; i += tw)
                    textureDrawSuperColor(tile, x + c + i, y + c + j, a, color, x, y, x + w - c, y + h - c, 0, 0);
        }
    }
}

extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);
extern UncompEntry *uncompMapEnd[];     // &D_006E5E84: the page list heads, 8 bytes per page

#ifndef FAYDARK_PC
static inline void dmaSet(int reg, int value) { *(volatile int *)reg = value; }
#endif

// Sends the scratchpad bytes up to p->cur (the DMA tag chain being collected at 0x70000000) to
// one 4 KB page of the decompression ring (the oldest page not used in the last 3 frames is freed first), in at most
// 0xFF0 bytes; the rest is moved down to the scratchpad start and p->cur follows. The page is chained after *prevLink,
// its DMA tag goes into **prevTag (ending the chain when `last` is set and nothing is left over).
void putBlock(_texture *t, Packet *p, struct uncompMap ***prevLinkArg, int **prevTag, int last)
{
    UncompEntry ***prevLink = (UncompEntry ***)prevLinkArg;
    t->drawFrame = drawFrameNm;
    while (uncompMap[uncompSpin].owner && uncompMap[uncompSpin].owner->drawFrame > drawFrameNm - 3) {
        uncompSpin++;
        if (uncompSpin >= UNPACKED_PAGES)
            uncompSpin = 0;
    }
    _texture *old = uncompMap[uncompSpin].owner;
    if (old) {
        UncompEntry *e = &uncompMap[(old->data - uncompCache) >> 12];
        old->data = 0;
        while (e) {
            e->owner = 0;
            e = e->next;
        }
    }
    int slot = uncompSpin;
    uncompMap[slot].owner = t;
#ifndef FAYDARK_PC
    int page = (ptrint)uncompCache + (slot << 12);
#endif
    ptrint cur = (ptrint)p->cur;
    int size = (int)(cur - DEVICE(0x70000000));
#ifdef FAYDARK_PC
    if (size > 0xFF0)
        size = 0xFF0;
    memcpy(uncompCache + (slot << 12) + 0x10, (void *)DEVICE(0x70000000), (size + 15) & ~15);
#else
    dmaSet(0x1000E010, 0x100);
    dmaSet(0x1000D010, page + 0x10);
    dmaSet(0x1000D080, 0x70000000);
    if (size > 0xFF0)
        size = 0xFF0;
    dmaSet(0x1000D020, (size + 15) >> 4);
    asm volatile("sync");
    dmaSet(0x1000D000, 0x100);
    asm volatile("sync");
    while (!(*(volatile int *)DEVICE(0x1000E010) & 0x100)) ;
#endif
    ptrint left = cur - size;
    int rest = (int)(left - DEVICE(0x70000000));
    if (rest > 0)
        memcpy((void *)DEVICE(0x70000000), (void *)((ptrint)size + DEVICE(0x70000000)), rest);
    p->cur = (unsigned *)left;
    if (*prevLink)
        **prevLink = &uncompMap[uncompSpin];
    *(FILE_POINTER(char) *)*prevTag = uncompCache + (uncompSpin << 12);
    *prevLink = &uncompMap[uncompSpin].next;
#ifdef FAYDARK_PC
    int *tag = (int *)(uncompCache + (uncompSpin << 12));
#else
    int *tag = (int *)(((ptrint)uncompCache + (uncompSpin << 12)) | 0x20000000);
#endif
    if (last && rest == 0)
        *tag = (size >> 4) | 0x60000000;
    else
        *tag = (size >> 4) | 0x20000000;
    *prevTag = tag + 1;
    uncompSpin++;
    if (uncompSpin >= UNPACKED_PAGES)
        uncompSpin = 0;
}

extern char clearing;
extern char texturesAreDecompressing;
extern int engineFullFrameMode;
int vqDecompress(_texture *t, int page);
extern "C" int SleepThread(void);

#ifdef FAYDARK_PC
extern bool hostOn();
extern bool hostHasTime(int of, int thousandths);       // port/platform/host.cpp
#endif
// The frame has used up its time (H-blank counter of the engine), unless somebody waits for the buffer.
static inline int outOfTime()
{
    if (textureUncompBufferLocked || clearing)
        return 0;
#ifdef FAYDARK_PC
    if (hostOn())               // the same time as in rowTimeIsUp: with two clocks it went round without unpacking anything
        return !hostHasTime(1, 3);
#endif
    int full = 18780;
    unsigned limit;
    if (engineFullFrameMode)
        limit = full;
    else
        limit = full / 2;
    return *(volatile unsigned *)DEVICE(0x10000000) > limit;     // PC64: the EE's timer 0
}
static inline void waitForTime()
{
    while (outOfTime())
        SleepThread();
}

// A GIF tag for `size` quadwords of image data.
static inline void openImage(Packet &p, int size, int eop)
{
    ((unsigned long *)p.cur)[0] = size | ((unsigned long)eop << 15) | (2UL << 58);
    ((unsigned long *)p.cur)[1] = 0;
    p.cur += 4;
}

// An entry of the table for the short codes: the symbol and the length of the code that the next eight bits start with (0 = a longer one).
struct ShortCode {
    short symbol;
    short length;
};
#define SHORT_CODES ((ShortCode *)DEVICE(0x70003800))

// The same with 1126 lines (of the H-blank counter) less: what a row of blocks can take.
static inline int rowTimeIsUp()
{
#ifdef FAYDARK_PC
    if (hostOn())               // time of its own: what waits for the display does not count
        return !hostHasTime(1, 3);
#endif
    int full = 18780;
    unsigned limit;
    if (engineFullFrameMode)
        limit = full - 1126;
    else
        limit = full / 2 - 1126;
    return *(volatile unsigned *)DEVICE(0x10000000) > limit;     // PC64: the EE's timer 0
}
static inline int outOfRowTime()
{
    if (textureUncompBufferLocked || clearing)
        return 0;
    return rowTimeIsUp();
}

// The decompression thread: takes textures from the ring decodeQ and unpacks them into the decompression ring as chains of GS packets, as long as the
// frame leaves time for it; then it sleeps until texProcessDecompress wakes it, and goes on where it was. A texture that is packed the other way
// (flag 1) is left to vqDecompress. This one's data: a pointer to the palette (256 colours), what each texel is often followed by (8 texels for each of the
// 256), and the Huffman tables; then rectangles of blocks (four bytes: from x, y to x, y in blocks of 16 by 16), each with a pointer to the bits of
// every block, up to a -1.
void texDecompressThread(void *)
{
    static int x1, y1, x2, y2, y;
    static const signed char tab[5] = { -1, -16, -17, -15, -2 };    // from which of the texels before a texel is copied
    ShortCode *codes = SHORT_CODES;
    int *prevTag;
    struct uncompMap **prevLink;
    int data;
    Packet pk;
    signed char *src = 0;
    pk.cur = (unsigned *)DEVICE(0x70000000);
    SleepThread();
    unsigned char *next = 0;
    short *symbols = 0;
    int *offsets = 0;
    int *limits = 0;
    int open = 0;
    while (1) {
        while (decodeQHead == decodeQTail || textureUncompBufferLocked || clearing || rowTimeIsUp()) {
            if (decodeQHead == decodeQTail || textureUncompBufferLocked || clearing)
                texturesAreDecompressing = 0;
            SleepThread();
        }
        _texture *t = decodeQ[decodeQTail].tex;
        int page = decodeQ[decodeQTail].arg;
        if (!t || t->data) {
            decodeQTail = (decodeQTail + 1) & 0x3F;
            continue;
        }
        if (t->flags & 1) {
            if (vqDecompress(t, page))
                decodeQTail = (decodeQTail + 1) & 0x3F;
            continue;
        }
        if (!texDecodeStarted) {
            pk.cur = (unsigned *)DEVICE(0x70000000);
            open = 0;
            int tries = 0;
            int spin = uncompSpin;
            for (int i = (((unsigned short)t->size6 * 16 + 0xFFF) >> 12) + 4; i > 0; i--) {
                while (uncompMap[spin].owner && uncompMap[spin].owner->drawFrame > drawFrameNm - 3) {
                    spin++;
                    if (spin >= UNPACKED_PAGES)
                        spin = 0;
                    if (tries++ >= UNPACKED_PAGES - 1)
                        goto next;
                }
                _texture *old = uncompMap[spin].owner;
                if (old) {
                    UncompEntry *e = &uncompMap[(old->data - uncompCache) >> 12];
                    old->data = 0;
                    while (e) {
                        e->owner = 0;
                        e = e->next;
                    }
                }
                spin++;
                if (spin >= UNPACKED_PAGES)
                    spin = 0;
                if (tries++ >= UNPACKED_PAGES - 1)
                    goto next;
            }
            texturesAreDecompressing = 1;
            prevTag = &data;
            prevLink = 0;
            src = (signed char *)(char *)t->tableAt;
            pk.openGif(0, 1);
            pk.setReg(80, 0x1000000000000);
            pk.setReg(81, 0);
            pk.setReg(82, 0x1000000010);
            pk.setReg(83, 0);
            pk.closeGif();
            openImage(pk, 64, 1);
            unsigned char *tables = *(FILE_POINTER(unsigned char) *)src;
            src += 4;
            memcpy(pk.cur, tables, 1024);
            next = tables + 1024;
            pk.cur += 256;
            int count = *(int *)(tables + 3072);
            tables += 3076;
            symbols = (short *)tables;
            offsets = (int *)(symbols + count);
            limits = offsets + 18;
            int width = (t->width + 127) >> 7;
            pk.openGif(0, 1);
            pk.setReg(80, (long)width << 48);
            pk.closeGif();
            texDecodeStarted = t;
        }
        for (int i = 0; i < 256; i++) {
            int length, code;
            for (length = 1; length <= 8; length++) {
                code = i >> (8 - length);
                if (code <= limits[length])
                    break;
            }
            if (length > 8) {
                codes[i].symbol = 0;
                codes[i].length = 0;
            } else {
                codes[i].symbol = symbols[code + offsets[length]];
                codes[i].length = length;
            }
        }
        while (!outOfTime()) {
            if (!open) {
                if (*src == -1)
                    break;
                x1 = src[0];
                y1 = src[1];
                x2 = src[2];
                y2 = src[3];
                src += 4;
                open = 1;
                pk.openGif(0, 1);
                pk.setReg(82, (long)((x2 - x1) * 8 + 8) | ((long)((y2 - y1) * 8 + 8) << 32));
                pk.setReg(81, ((long)(x1 * 8) << 32) | ((long)(y1 * 8) << 48));
                pk.setReg(83, 0);
                pk.closeGif();
                openImage(pk, (y2 - y1 + 1) * 2048 * (x2 - x1 + 1) / 128, 1);
                y = y1;
            }
            int stride = (x2 - x1) * 8 + 8;
            while (!outOfRowTime()) {
                unsigned *out = pk.cur;
                int size = (x2 - x1 + 1) * 256;
                pk.cur = (unsigned *)((char *)out + size);
                for (int x = 0; x <= x2 - x1; x++) {
                    unsigned char block[256];
                    unsigned short *bits = *(FILE_POINTER(unsigned short) *)src;
                    src += 4;
                    int at = 0;
                    int last = 0;
                    for (int n = 0; n < 256; n++) {
                        unsigned v = bits[at >> 4] << 16 | bits[(at >> 4) + 1];
                        v <<= at & 15;
                        v >>= 16;
                        short *symbol;
                        int value = codes[v >> 8].length;       // the length of a short code, then the symbol, then the texel
                        if (value) {
                            at += value;
                            symbol = &codes[v >> 8].symbol;
                        } else {
                            for (int length = 9; ; length++) {
                                int code = v >> (16 - length);
                                if (code <= limits[length]) {
                                    at += length;
                                    symbol = symbols + code + offsets[length];
                                    break;
                                }
                            }
                        }
                        value = *symbol;
                        if (value >= 256) {
                            if (value >= 261)
                                value = (next + last * 8)[value - 261];
                            else
                                value = block[n + tab[value - 256]];
                        }
                        block[n] = value;
                        last = value;
                    }
                    int k = 0;
                    for (int r = 0; r < 8; r++) {
                        for (int m = 0; m < 8; m++) {
                            unsigned char *d = (unsigned char *)&out[x * 8 + r * stride + m];
                            d[0] = block[unscrambleTable[k++]];
                            d[1] = block[unscrambleTable[k++]];
                            d[2] = block[unscrambleTable[k++]];
                            d[3] = block[unscrambleTable[k++]];
                        }
                    }
                }
                int end;
                if (y == y2 && *src == -1)
                    end = 1;
                else
                    end = 0;
                while ((ptrint)pk.cur - DEVICE(0x70000000) > 0x1000)
                    putBlock(t, &pk, &prevLink, &prevTag, end);
                y++;
                if (y > y2) {
                    open = 0;
                    break;
                }
            }
        }
        if (open)
            continue;
        if (*src == -1) {
            while ((ptrint)pk.cur - DEVICE(0x70000000) > 0)
                putBlock(t, &pk, &prevLink, &prevTag, 1);
        }
        if (!open && *src == -1) {
            t->data = *(FILE_POINTER(char) *)&data;
            *prevLink = 0;
            texDecodeStarted = 0;
        }
next:;
    }
}

extern unsigned short *curVqPalette;
extern unsigned char huffmanTemp[][4];      // the 2x2 blocks: four palette numbers each

// Bits read from the top of a 64-bit word that is filled byte by byte.
struct BitReader {
    unsigned long bits;             // 0x00
    int count;                      // 0x08
    unsigned char *p;               // 0x0C

    BitReader() {}
    BitReader(unsigned char *start) { bits = 0; count = 0; p = start; }
    int get(int n)
    {
        if (n == 0)
            return 0;
        while (count < n) {
            bits |= (unsigned long)*p++ << (56 - count);
            count += 8;
        }
        int v = (int)(bits >> (64 - n));
        bits <<= n;
        count -= n;
        return v;
    }
    void unget(unsigned v, int n)
    {
        if (n) {
            bits = (bits >> n) | ((unsigned long)v << (64 - n));
            count += n;
        }
    }
};

// How many bits the Huffman code at the top of `v` has more than the shortest one: the first of the eight groups of four codes with a smaller
// one ends the search.
static inline int codeLength(unsigned v)
{
    int n;
#ifdef FAYDARK_PC
    for (n = 0; gbits[n ^ 3] <= (int)v; n++)
        ;
#else
// The list of the registers at the end is inferred: the code around the block fits retail only with this one.
asm("lui $9,%%hi(gbits)
	li %0,0
	addiu $9,$9,%%lo(gbits)
	pextlw %1,%1,%1
	.set noreorder
	lq $7,0($9)
	pextlw %1,%1,%1
	addi $9,$9,16
0:	pcgtw $8,$7,%1
	ppach $8,$0,$8
	ppacb $8,$0,$8
	lq $7,0($9)
	dsrl $8,$8,1
	plzcw $8,$8
	addi $9,$9,16
	addiu $8,$8,1
	srl $8,$8,3
	add %0,%0,$8
	addi $8,$8,-4
	bgez $8,0b
	nop
	.set reorder" : "=&r" (n), "=r" (v) : "1" (v) : "$1", "$2", "$3", "$4", "$5", "$7", "$8", "$9");
#endif
    return n;
}
// The next symbol of a stream packed with the tables processHuffman has made.
static inline int getSymbol(BitReader &b)
{
    int top = b.get(32);
    int left = gsubtracts[0] - codeLength((unsigned)top >> 2);
    unsigned low = top & ~(-1 << left);
    int symbol = ((unsigned)top >> left) - gsubtracts[left];
    b.unget(low, left);
    return symbol;
}

static inline int minInt(int a, int b) { return a < b ? a : b; }

// Unpacks a texture into the decompression ring as a chain of GS packets (putBlock sends each part): its palette, then every rectangle of 16x16
// blocks its block table lists. A block is either stored in the texture itself or in the texture page (24 bits: byte and bit offset); the picture
// is built from 2x2 blocks, whose numbers are Huffman packed. Returns 0 when no room was found in the ring.
int vqDecompress(_texture *t, int page)
{
    _texture *first = t;
    while (first->tableAt)
        first--;
    texDecodeStarted = t;
    Packet pk((void *)DEVICE(0x70000000));
    int spin = uncompSpin;
    int tries = 0;
    for (int i = 64; i > 0; i--) {
        while (uncompMap[spin].owner && uncompMap[spin].owner->drawFrame > drawFrameNm - 3) {
            spin++;
            if (spin >= UNPACKED_PAGES)
                spin = 0;
            if (tries++ >= UNPACKED_PAGES - 1) {
                texDecodeStarted = 0;
                return 0;
            }
        }
        _texture *old = uncompMap[spin].owner;
        if (old) {
            UncompEntry *e = &uncompMap[(old->data - uncompCache) >> 12];
            old->data = 0;
            while (e) {
                e->owner = 0;
                e = e->next;
            }
        }
        spin++;
        if (spin >= UNPACKED_PAGES)
            spin = 0;
        if (tries++ >= UNPACKED_PAGES - 1) {
            texDecodeStarted = 0;
            return 0;
        }
    }
    int data;
    int *prevTag;
    unsigned *src;
    struct uncompMap **prevLink;
    int colors, blocks;
    texturesAreDecompressing = 1;
    prevTag = &data;
    prevLink = 0;
    src = *(FILE_POINTER(unsigned) *)(char *)t->tableAt;
    curVqPalette = (unsigned short *)src;
    pk.openGif(0, 1);
    pk.setReg(80, 0x1000000000000);
    pk.setReg(81, 0);
    pk.setReg(82, 0x1000000010);
    pk.setReg(83, 0);
    pk.closeGif();
    openImage(pk, 64, 1);
    colors = ((unsigned short *)src)[0];
    blocks = ((unsigned short *)src)[1];
    src++;
    int n = 0;
    unsigned *to = pk.cur;
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++)
            to[(x & 7) + ((y >> 1) << 5) + (((y & 1) << 3) + ((x >> 3) << 4))] = src[n++];
    }
    pk.cur += 256;
    src += colors;
    waitForTime();
    unsigned *tables = src;
    unsigned *symbols = src;                // the second table: behind the first one's end, a pair with -1
    symbols++;
    while (symbols[1] != -1)
        symbols += 2;
    symbols += 2;
    unsigned *p = symbols;
    p++;
    while (p[1] != -1)
        p += 2;
    src = p + 2;
    processHuffman(tables);
    BitReader codes((unsigned char *)src);
    if (*tables == 0) {
        memset(huffmanTemp, 0, blocks * 4);
    } else {
        for (int i = 0; i < blocks; i++) {
            waitForTime();
            for (int j = 0; j < 4; j++)
                huffmanTemp[i][j] = getSymbol(codes);
        }
    }
    processHuffman(symbols);
    int width = (t->width + 127) >> 7;
    pk.openGif(0, 1);
    pk.setReg(80, (long)width << 48);
    pk.closeGif();
    waitForTime();
    int columns = (t->width + 15) / 16;
    int rows = (t->height + 15) / 16;
    int xBits = 1;
    int yBits = 1;
    while (columns >= 1 << xBits)
        xBits++;
    while (rows >= 1 << yBits)
        yBits++;
    BitReader in((unsigned char *)(char *)t->tableAt + 4);
    while (1) {
        int x0 = in.get(xBits);
        int y0 = in.get(yBits);
        int x1 = in.get(xBits);
        int y1 = in.get(yBits);
        if (x1 < x0)
            break;
        pk.openGif(0, 1);
        pk.setReg(82, (long)((x1 - x0) * 8) | ((long)((y1 - y0) * 8) << 32));
        pk.setReg(81, ((long)(x0 * 8) << 32) | ((long)(y0 * 8) << 48));
        pk.setReg(83, 0);
        pk.closeGif();
        openImage(pk, (x1 - x0) * (y1 - y0) * 16, 1);
        int stride = (x1 - x0) * 8;
        int x, y;
        for (y = y0; y < y1; y++) {
            waitForTime();
            unsigned char *out = (unsigned char *)pk.cur;
            pk.cur = (unsigned *)(out + (x1 - x0) * 256);
            for (x = x0; x < x1; x++) {
                int endX = minInt(x * 16 + 16, t->width);
                int endY = minInt(y * 16 + 16, t->height);
                int row = 0;
                BitReader *b;
                BitReader far;
                unsigned char block[256];
                if (in.get(1)) {
                    int at = in.get(24);
                    int bit = at & 7;
                    at >>= 3;
                    int slot = texturePageTable[page];
                    unsigned char *p;
                    if (slot < LEVEL_PAGES)
                        p = (unsigned char *)(void *)world->segmentCache + (texturePageSegLoc[slot][at >> 17] << 17) + (at & 0x1FFFF);
                    else
                        p = (unsigned char *)texturePageLoc[slot] + at;
                    far = BitReader(p);
                    far.get(bit);
                    far.get(1);
                    b = &far;
                } else
                    b = &in;
                int px, py, a, c;
                if (*symbols == 0) {
                    for (py = y * 16; py < endY; py += 2) {
                        a = row * 32;
                        c = a + 16;
                        row++;
                        for (px = x * 16; px < endX; px += 2) {
                            block[a++] = huffmanTemp[0][0];
                            block[a++] = huffmanTemp[0][1];
                            block[c++] = huffmanTemp[0][2];
                            block[c++] = huffmanTemp[0][3];
                        }
                    }
                } else {
                    for (py = y * 16; py < endY; py += 2) {
                        a = row * 32;
                        c = a + 16;
                        row++;
                        for (px = x * 16; px < endX; px += 2) {
                            int s = getSymbol(*b);
                            block[a++] = huffmanTemp[s][0];
                            block[a++] = huffmanTemp[s][1];
                            block[c++] = huffmanTemp[s][2];
                            block[c++] = huffmanTemp[s][3];
                        }
                    }
                }
                int k = 0;
                for (py = 0; py < 8; py++) {
                    for (px = 0; px < 8; px++) {
                        unsigned char *d = (unsigned char *)&((unsigned *)out)[(x - x0) * 8 + py * stride + px];
                        d[0] = block[unscrambleTable[k++]];
                        d[1] = block[unscrambleTable[k++]];
                        d[2] = block[unscrambleTable[k++]];
                        d[3] = block[unscrambleTable[k++]];
                    }
                }
            }
            while ((ptrint)pk.cur - DEVICE(0x70000000) > 0x1000)
                putBlock(t, &pk, &prevLink, &prevTag, 0);
        }
    }
    putBlock(t, &pk, &prevLink, &prevTag, 1);
    while ((ptrint)pk.cur - DEVICE(0x70000000) > 0)
        putBlock(t, &pk, &prevLink, &prevTag, 1);
    t->data = *(FILE_POINTER(char) *)&data;
    *prevLink = 0;
    texDecodeStarted = 0;
    return 1;
}

// Queues the texture at (x, y) drawn with subtractive blending
// in `color` (a GS packet with the blend state, then drawTexture for the quad, then the closing sizes).
void textureDrawColorSubtractive(_texture *t, int x, int y, int a, unsigned int color)
{
    if (GLISTSIZE - (glistp - gstart) >= 3000) {
        Packet pk;
        unsigned *start = (unsigned *)glistp;
        unsigned *p = start;
        pk.tag = p;
        p = start + 2;
        *p = 0x11000000;                                    // FLUSH
        p = start + 3;
        pk.vif = (int *)p;
        *p = 0x50000000;                                    // DIRECT
        p = start + 4;
        pk.gif = p;
        ((unsigned long *)p)[0] = 0x1000000000008000;       // the GIF tag: registers follow (A+D)
        ((unsigned long *)p)[1] = 0xE;
        p += 4;
        ((unsigned long *)p)[0] = 0;
        ((unsigned long *)p)[1] = GS_TEXFLUSH;
        p += 4;
        ((unsigned long *)p)[0] = 0;
        ((unsigned long *)p)[1] = GS_TEX0;
        p += 4;
        ((unsigned long *)p)[0] = 1;
        ((unsigned long *)p)[1] = GS_TEX1;
        p += 4;
        p[0] = color;
        ((float *)p)[1] = 0.0f;                             // Q
        ((unsigned long *)p)[1] = GS_RGBAQ;
        p += 4;
        ((unsigned long *)p)[0] = 0x80000000A1;
        ((unsigned long *)p)[1] = GS_ALPHA;
        p += 4;
        ((unsigned long *)p)[0] = 0x156;
        ((unsigned long *)p)[1] = GS_PRIM;
        p += 4;
        ((unsigned long *)p)[0] = 0x3001D;
        ((unsigned long *)p)[1] = GS_TEST;
        p += 4;
        pk.cur = p;
        drawTexture(pk, t, x, y + 1, 0, 0, t->width, t->height);
        p = pk.cur;
        *(unsigned long *)pk.gif |= (((unsigned long *)p - (unsigned long *)pk.gif) - 2) >> 1;
        *pk.vif |= ((char *)p - (char *)pk.vif - 4) >> 4;
        *(long *)pk.tag = ((((unsigned long *)p - (unsigned long *)pk.tag) - 2) >> 1) | 0x10000000;
        if (((*(long *)pk.tag >> 28) & 7) == 1) {
            *(long *)pk.tag = (*(long *)pk.tag & ~0x70000000) | 0x60000000;
        } else {
            ((unsigned long *)p)[0] = 0x60000000;
            ((unsigned long *)p)[1] = 0;
            p += 4;
            pk.tag = 0;
            pk.cur = p;
        }
        void *list = glistp;
        glistp = (unsigned long long *)p;
        drawAddToList(list, a, t, 0, 1);
    }
}

extern char supersampleMode;
extern int engineFullFrameMode;
int engineGetField();

// Appends to the packet the GS registers of a textured quad: the texture's w x h at (x, y) with the texel rectangle (u0, v0)-(u1, v1). Full-frame (interlaced) mode draws it as
// two field-sized strips, supersampling moves it by a field's worth of lines, the plain mode is one sprite.
#ifdef FAYDARK_PC
extern void (*drawingShown)(int fresh, int red, int green, int blue, bool black);
#endif
void drawTexture(Packet &pk, _texture *t, int x, int y, int u0, int v0, int u1, int v1)
{
#ifdef FAYDARK_PC
    if (supersampleMode && drawingShown) {      // whole: these textures hold their even lines in the upper half and the odd ones in the lower, one for each field of a television
        pk.setReg(GS_SCANMSK, 1);               // no value of the PS2's: tells the renderer to put the lines together
        pk.setUV(u0 * 16 + 4, v0 * 16 + 8);
        pk.setXY(x * 32 + 0x5800, y * 16 + 0x7200);
        pk.setUV(u1 * 16 + 4, v1 * 16 + 8);
        pk.setXY((x + t->width) * 32 + 0x5800, (y + t->height) * 16 + 0x7200);
        pk.setReg(GS_SCANMSK, 0);
        return;
    }
#endif
    if (engineFullFrameMode) {
        x <<= 5;
        y <<= 4;
        x += 0x5800;
        y += 0x7200;
        int odd = (y & 0x10) ? 2 : 3;
        int even = (y & 0x10) ? 3 : 2;
        int y1 = y + t->height * 16;
        int x1 = x + t->width * 32;
        int va = v0 * 8;
        int vb = v1 * 8;
        int half = (t->height >> 1) * 16;
        pk.setReg(GS_SCANMSK, odd);
        pk.setUV(u0 * 16 + 4, va + 4);
        pk.setXY(x, y);
        pk.setUV(u1 * 16 + 4, vb + 4);
        pk.setXY(x1, y1);
        pk.setReg(GS_SCANMSK, even);
        pk.setUV(u0 * 16 + 4, half + va);
        pk.setXY(x, y);
        pk.setUV(u1 * 16 + 4, half + vb);
        pk.setXY(x1, y1);
        pk.setReg(GS_SCANMSK, 0);
    } else if (supersampleMode) {
        x <<= 5;
        y <<= 4;
        x += 0x5800;
        y += 0x7200;
        int dv;
        if (y & 0x10) {
            y = (engineGetField() & 1) ? y + 0x10 : y - 0x10;
            dv = (engineGetField() & 1) ? (t->height >> 1) * 16 : -4;
        } else {
            dv = (engineGetField() & 1) ? 0 : (t->height >> 1) * 16 - 4;
        }
        pk.setUV(u0 * 16 + 4, v0 * 8 + dv + 4);
        pk.setXY(x, y);
        pk.setUV(u1 * 16 + 4, v1 * 8 + dv + 4);
        pk.setXY(x + t->width * 32, y + t->height * 16);
    } else {
        x <<= 4;
        y <<= 4;
        x += 0x6C00;
        y += 0x7200;
        pk.setUV(u0 * 16 + 8, v0 * 16 + 8);
        pk.setXY(x, y);
        pk.setUV(u1 * 16 + 8, v1 * 16 + 8);
        pk.setXY(x + t->width * 16, y + t->height * 16);
    }
}

// Queues a filled rectangle from (x0, y0) to (x1, y1) in the
// colour word `color` (positions in 1/16 pixels; doubled in x with supersampling) as a GS packet.
void rectangleDraw(int x0, int y0, int x1, int y1, int a, unsigned int color)
{
    if (GLISTSIZE - (glistp - gstart) >= 3000) {
        Packet pk(glistp);
        pk.openDma();
        pk.direct(7);
        pk.openGif(0, 1);
        pk.setColor(color);
        pk.setReg(GS_ALPHA, 0x44);
        pk.setReg(GS_PRIM, 0x46);
        pk.setReg(GS_TEST, 0x31001);
        if (supersampleMode) {
            x0 <<= 5;
            y0 <<= 4;
            x1 <<= 5;
            y1 <<= 4;
            x0 += 0x5800;
            y0 += 0x7200;
            x1 += 0x5800;
            y1 += 0x7200;
        } else {
            x0 <<= 4;
            y0 <<= 4;
            x1 <<= 4;
            y1 <<= 4;
            x0 += 0x6C00;
            y0 += 0x7200;
            x1 += 0x6C00;
            y1 += 0x7200;
        }
        pk.setReg(GS_XYZ2, x0 | ((long)y0 << 16) | (0xA000L << 20));
        pk.setReg(GS_XYZ2, x1 | ((long)y1 << 16) | (0xA000L << 20));
        pk.closeGif();
        pk.closeDma();
        void *list = glistp;
        glistp = (unsigned long long *)pk.cur;
        drawAddToList(list, a, 0, 0, 0);
    }
}
