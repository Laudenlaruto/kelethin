// The game's side of the tests that run the game: its start as main() does it, without what draws, and a look at its objects.
#include "../../src/main/objectlists.h"
#include "../../src/main/list.h"
#include "start.h"
#include <typeinfo>

extern char gameHeap[];
extern int gameHeapSize;
void memInit(void *, int);
void cdInit();
void emathInit();
void textureAllocateCacheBuffer();
void textureInit(int, int);
void blockAllocInit();
void soundInit(float);
void scriptInit();
void animInit();
void objectInit();
void worldInit();
void floorInit();
void P_Init();
void lightInit();
void cutInitNet();
void commInitNet();
void DLG_InitNet();
void hudInitNet();
void inventoryInitNet();
void textInitNet();
void shopInitNet();
namespace item { void picInit(); }
void MC_Init(int);
void DLG_Init();
void gameobjInit();
void gameBoot();
void gameInit();
void gameInitGlobalSounds();
void lumpLock(int);
void gameLoadWorld(char *);
extern ListHead offTheGrid_00486890;
extern Font *defaultFont, *mediumFont, *smallFont;
extern _texture *haloTexture1, *haloTexture2, *haloTexture3, *haloTexture4, *haloTexture5, *haloTexture6, *haloTexture7, *haloTexture8;
extern unsigned eRandState, syncRandState;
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

void drawInit();
void initVIF();
void initSupersample();
struct sceDmaChan;
extern "C" sceDmaChan *sceDmaGetChan(int);
extern sceDmaChan *dmaVif0_00486A40, *dmaVif1_00486A44, *dmaGif_00486A3C;
extern int engineDrawBufferStartAddress, displayBuffer1StartAddress, displayBuffer2StartAddress, engineEnvTexAddress, engineShadowTexAddress, textureBufferStartAddress_00486A34;

extern "C" void startGame(int draws)
{
    memInit(gameHeap, gameHeapSize);
    cdInit();
    emathInit();
    textureAllocateCacheBuffer();
    int place = 0x200000;
    if (draws) {
        // as engineInit() shares the graphics memory out: the frame, twice what is shown, the reflections, the shadows, then textures
        engineDrawBufferStartAddress = 0;
        displayBuffer1StartAddress = 1280 * 448 * 4;
        displayBuffer2StartAddress = displayBuffer1StartAddress + 640 * 224 * 4;
        engineEnvTexAddress = displayBuffer2StartAddress + 640 * 224 * 4;
        engineShadowTexAddress = engineEnvTexAddress + 0x10000;
        place = textureBufferStartAddress_00486A34 = engineShadowTexAddress + 0x1000;
    }
    textureInit(place, 0x400000 - place);
    if (draws) {
        dmaVif0_00486A40 = sceDmaGetChan(0);
        dmaVif1_00486A44 = sceDmaGetChan(1);
        dmaGif_00486A3C = sceDmaGetChan(2);
        drawInit();
        initVIF();
        initSupersample();
    }
    blockAllocInit();
    listInit();
    soundInit(1.0f);
    scriptInit();
    animInit();
    objectInit();
    worldInit();
    floorInit();
    lumpLoad((char *)"engine.lmp");
    lumpLoad((char *)"font.lmp");
    lumpLock(100000);
    P_Init();
    lightInit();
    cutInitNet();
    commInitNet();
    DLG_InitNet();
    hudInitNet();
    inventoryInitNet();
    textInitNet();
    shopInitNet();
    item::picInit();
    MC_Init(0);
    DLG_Init();
    gameobjInit();
    gameBoot();
    gameInit();
    lumpLoad((char *)"mouth.lmp");
    lumpLoad((char *)"gtext.lmp");
    lumpLoad((char *)"interfac.lmp");
    lumpLock(100);
    lumpLoad((char *)"fx.lmp");
    lumpLock(50);
    gameInitGlobalSounds();
    defaultFont = (Font *)lumpFindResource((char *)"font.lmp", (char *)"gamefonta.fnt");
    mediumFont = (Font *)lumpFindResource((char *)"font.lmp", (char *)"gamefontmed.fnt");
    smallFont = (Font *)lumpFindResource((char *)"font.lmp", (char *)"gamefontsmall.fnt");
    haloTexture1 = (_texture *)lumpFindResource((char *)"engine.lmp", (char *)"halo1.tex");
    haloTexture2 = (_texture *)lumpFindResource((char *)"fx.lmp", (char *)"halo2.tex");
    haloTexture3 = (_texture *)lumpFindResource((char *)"fx.lmp", (char *)"halo3.tex");
    haloTexture4 = (_texture *)lumpFindResource((char *)"fx.lmp", (char *)"halo4.tex");
    haloTexture5 = (_texture *)lumpFindResource((char *)"fx.lmp", (char *)"wisphalo.tex");
    haloTexture6 = (_texture *)lumpFindResource((char *)"fx.lmp", (char *)"halo5.tex");
    haloTexture7 = (_texture *)lumpFindResource((char *)"fx.lmp", (char *)"halo7.tex");
    haloTexture8 = (_texture *)lumpFindResource((char *)"fx.lmp", (char *)"halo8.tex");
}

static void visit(ListHead *list, void (*tell)(const ObjectSeen *))
{
    __listNode *n;
    for (ListSafeIterator it(list, 0); (n = it.back) != 0; it.next()) {
        GameObject *o = (GameObject *)n->object;
        ObjectSeen s;
        s.type = typeid(*o).name();
        s.name = o->name;
        s.tags = o->tags;
        s.pos = &o->pos.x;
        s.radius = o->radius;
        s.height = o->height;
        s.flags = o->flags;
        s.heading = o->heading;
        s.seed = o->seed;
        s.c28 = o->c28;
        s.c29 = o->c29;
        s.object = o;
        tell(&s);
    }
}

extern "C" void visitObjects(void (*tell)(const ObjectSeen *))
{
    for (int y = 0; y < 120; y++)
        for (int x = 0; x < 120; x++) {
            visit(&objectGrid[y][x], tell);
            visit(&ghostObjectGrid[y][x], tell);
        }
    visit(&offTheGrid_00486890, tell);
}

extern "C" void randomStates(unsigned *a, unsigned *b)
{
    *a = eRandState;
    *b = syncRandState;
}
