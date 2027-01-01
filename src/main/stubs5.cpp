// Small functions of 3-5 instructions: gp-relative getters/setters, tail-call thunks, libc/libstdc++ one-liners.
#define GAMEOBJECT_MEMORY        // GameObject::operator new
struct __amx;

extern void *uncompCacheAlloc;
extern char textureUncompBufferLocked;
extern float desiredMusicDuckAmount;
extern short infoMessageTimer;
extern int queueStart;
extern int queueEnd;
extern char language;
extern int coreLoading;
extern int coreLoadingStart;
extern int drawFrameNm;
struct HaloDef;
extern HaloDef *halos;
extern int nmHalos;
extern int coreInterfaceFadeUpVal[4];
extern char loadName[];

int DLG_Active();
int playerSelectionRunning();
int gameCheckPlayerAlive();

int textureGetCacheBufferSize() { return uncompCacheAlloc ? 0x500100 : 0; }
void texturePrepareToLockCacheBuffer() { textureUncompBufferLocked = 1; }
char *soundGetGlobalDialogFilename() { return "mouth.vat"; }
void soundSetMusicDuckAmount(float f) { desiredMusicDuckAmount = 1.0f - f; }
int hudInfoMessageShowing() { return infoMessageTimer != 0; }
int commandQueueEmpty() { return queueStart == queueEnd; }
char *MC_GetLoadName() { return loadName; }
int getSummaryWidth() { return language ? 0x14E : 0x10D; }
int getSummaryGap() { return language ? 4 : 9; }
int getSliderWidth()
{
    int w = language ? 0x14E : 0x10D;
    return w - 0x3D;
}

void coreStartLoading()
{
    coreLoading = 10;
    coreLoadingStart = drawFrameNm;
}

void coreInterfaceFadeUp(int i) { coreInterfaceFadeUpVal[i] = 0; }

int amxDialogRunning(__amx *amx, int *params) { return DLG_Active(); }
int amxPlayerSelRunning(__amx *amx, int *params) { return playerSelectionRunning(); }
int amxCheckPlayerAlive(__amx *amx, int *params) { return gameCheckPlayerAlive(); }

#include "../ptrint.h"
#include "gameobject.h"
#include "monsters.h"
#include "model.h"
Web::Web(int count, int speed)
{
    f30 = count;
    this->speed = speed;
    f2C = 0;
    life = 0;
}
void Web::reset() { f2C = 1; }
int Web::bDrawing() { return life != 0; }
int Web::bActive() { return f2C != 0; }

void Savepoint::saveActivate() { burstFrame = 1; }

int modelGetNmShadowPoints(_modelHeader *h)
{
    return *(int *)((char *)h + (h->shadowAt << 4) + 4);
}

void modelSetHalo(HaloDef *h, int n)
{
    halos = h;
    nmHalos = n;
}

// draw is shared with the vblank interrupt handler (it scans and writes the struct): volatile in the original, which
// keeps &draw in a register and reads `lw 8(v1)` instead of folding the offset into the symbol (config/volatile_globals.txt)
extern volatile int draw[];
int engineGetField() { return draw[2]; }

extern long long partlist[] asm("partlist.1103");
void Skelight::dropItem(int item) { partlist[0] = 0; }

#include "megatileroot.h"
float mtcGetweight2(int i, float f, const char *a, const char *b);
float mtcGetweight(int i, float f, const char *a, const char *b) { return mtcGetweight2(i, f, a, b); }
float mtcGetCurvi(int i, float f, const char *name) { return mgrg->main.curvi; }
float mtcGetBranchi(int i, float f, const char *name) { return mgrg->main.branch; }

void *GameObject::operator new(__SIZE_TYPE__ n) { return blockAlloc(n); }

typedef void (*pfv)();
extern pfv __new_handler[];
pfv set_new_handler(pfv f)
{
    pfv old = __new_handler[0];
    __new_handler[0] = f;
    return old;
}

