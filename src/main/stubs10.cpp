// Small engine/model/texture/net helpers (4-12 instructions).
#include "../ptrint.h"
#include "point.h"
#include "model.h"
#include "texture.h"
#include "font.h"

class GameObject;

void textureInitTexture(_texture *t);
void *objectFindObject(char *name, GameObject **out, int mode);

extern int engineDisable30fps;
extern int compositeAlpha;
extern int fullFrameMode;
extern int engineFullFrameMode;
extern int trippleBufferMode;
extern void *uncompCacheAlloc;
extern void *uncompCacheBuffer;
extern TexCacheEntry cache_006E5D80[];
extern AlwaysLoadedPage alwaysLoadedPage[];
extern int nmAlwaysPages;
extern int vblankHID;
extern int nmTasks;

typedef GameObject *(*CreateByNameFn)(char *, Point3, short, char **);
void objectSetCreateByNameFunction(CreateByNameFn fn);
void objectSetFilterFunction(int (*fn)(char *));
GameObject *createByName(char *name, Point3 pos, short a, char **b);
int neverSaveAlwaysLoadFromLump(char *name);

int netSendMessage(int handle, unsigned char *buf, int len);
void memFree(void *p);
void drawRemoveInterrupts();
extern "C" int DisableIntc(int n);
extern "C" int RemoveIntcHandler(int n, int id);

void gameobjInit()
{
    objectSetCreateByNameFunction(createByName);
    objectSetFilterFunction(neverSaveAlwaysLoadFromLump);
}

struct ModelCollision {
    int f[6];
};

ModelCollision *modelGetCollision(_modelHeader *h, int i)
{
    if (h->collisionAt == 0)
        return 0;
    return (ModelCollision *)((char *)h + (h->collisionAt << 4)) + i;
}

struct ModelPrimaryBone
{
    char pad000[6];
    signed char value;
    char pad007[3];
};

signed char modelGetPrimaryBone(_modelHeader *h, int i)
{
    ModelPrimaryBone *entries = (ModelPrimaryBone *)&h->tables[h->nmLods * (h->nmParts + 1)];
    return entries[i].value;
}

extern int shopMsgHandle;

void msgShopSell(int a, int b, char c, int d, int e, int f, int g)
{
    unsigned char buf[0x190];
    buf[0] = 1;
    buf[1] = a;
    *(short *)(buf + 2) = d;
    *(int *)(buf + 4) = b;
    *(short *)(buf + 8) = e;
    buf[10] = c;
    buf[11] = f;
    buf[12] = g;
    netSendMessage(shopMsgHandle, buf, 13);
}

#ifdef FAYDARK_PC
extern bool hostOn();       // port/platform/host.cpp
#endif

void engineSetVideoMode(bool b)
{
#ifdef FAYDARK_PC
    if (b && hostOn())          // 30 pictures a second, which the PS2 needed for a while after loading
        return;
#endif
    if (!engineDisable30fps && compositeAlpha >= 0x80 && fullFrameMode != b) {
        engineFullFrameMode = b;
        fullFrameMode = b;
        trippleBufferMode = b ^ 1;
    }
}

void textureFreeCacheBuffer()
{
    if (uncompCacheAlloc) {
        memFree(uncompCacheAlloc);
        uncompCacheAlloc = 0;
        uncompCacheBuffer = 0;
    }
}

void textureUnlock(_texture *t)
{
    cache_006E5D80[t->cacheIndex].refs--;
}

// A page of the texture cache that cacheclear.cpp loads at the start of a level and keeps.
void texAddAlwaysLoadedPage(int page)
{
    alwaysLoadedPage[nmAlwaysPages].page = page;
    alwaysLoadedPage[nmAlwaysPages].data = 0;
    nmAlwaysPages++;
}

void engineClear()
{
    DisableIntc(2);
    RemoveIntcHandler(2, vblankHID);
    drawRemoveInterrupts();
}

void fontInitFont(Font *f)
{
    RELOCATE(FontGlyph, f->glyphs, f);
    RELOCATE(FontKern, f->kerns, f);
    RELOCATE(_texture, f->texture, f);
    textureInitTexture(f->texture);
}

extern int textureBufferStartAddress asm("textureBufferStartAddress_0048695C");
extern int textureBufferSize;
extern int textureMaxBlockSize;
extern char textureUncompBufferLocked;
void textureInternalInit();
void cacheClear();

void textureInit(int start, int end)
{
    int off = start & 0xFF;
    textureBufferStartAddress = (start + 0xFF) >> 8;
    textureBufferSize = (end - off) >> 8;
    textureInternalInit();
    textureMaxBlockSize = textureBufferSize - 1;
}

void textureLock(_texture *t)
{
    if (t->flag18) {
        TexCacheEntry *e = cache_006E5D80 + t->cacheIndex;
        e->refs = e->refs + 1;
    }
}

void texturePackDown()
{
    char v = textureUncompBufferLocked;
    if (v != 0 && v < 10)
        textureUncompBufferLocked = (unsigned char)textureUncompBufferLocked + 1;
    cacheClear();
}

void *objectFindObject(char *name)
{
#ifdef FAYDARK_PC
    GameObject *o[2];           // one object and the 0 behind it, for which the original has no room
    objectFindObject(name, o, 2);
    return o[0];
#else
    GameObject *o;
    objectFindObject(name, &o, 2);
    return o;
#endif
}

void enginePrintTasks()
{
    for (int i = 0; i < nmTasks; i++)
        ;
}
