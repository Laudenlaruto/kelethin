// The game's side of the play test: a new game in a level, then one step of it at a time, as gameLoop() does it, without what draws.
#include "../../src/main/objectlists.h"
#include "../../src/main/animationstate.h"
#include "../../src/main/player.h"
#include "../../src/main/playergold.h"
#include "../../src/main/pad.h"
#include "../../src/main/camera.h"
#include "../../src/main/texture.h"
#include "playtest.h"

void playerInit(int p, int race, char *name, signed char look0, signed char look1, signed char look2, signed char look3, char *stats);
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void worldRunWaterTask();
void inventoryInit();
void gameSetObjectVis();
void plotRouteTask();
void gameMiscTaskSync();
void textMessageProcess();
void commProcess();
void startNewWorld();
void scriptRun();
void enumerateAlivePlayers();
void P_Clear();
void coreGameStep(int n, int unused);
void animFrame();
void cdProcess();
extern char levelName[];
extern int nmPlayers, gamePlayersPresent, gameDifficulty, frameNm, drawFrameNm, coreLoading;
extern char coreLoadingScreenRunning, worldDrawEnable;
extern unsigned eRandState, syncRandState, asyncRandState;
extern unsigned long long *gstart, *glistp;
extern padStateData stateData[];
extern struct pad pad[4];
static unsigned long long drawn[0x10000] __attribute__((aligned(64)));

extern "C" void newGame(const char *level, int race, unsigned random, int draws)
{
    startGame(draws);
    eRandState = syncRandState = asyncRandState = random;
    nmPlayers = 1;
    gameDifficulty = 1;
    playerInit(0, race, (char *)"Tester", 0, 0, 0, 0, 0);
    gamePlayersPresent = 1;
    engineAddTask(worldRunWaterTask, 0, (char *)"runwater", 2);
    inventoryInit();
    engineAddTask(gameSetObjectVis, 0, (char *)"gameSetObjectVis", 0);
    engineAddTask(plotRouteTask, 1000, (char *)"plotroute", 0);
    engineAddTask(gameMiscTaskSync, 1, (char *)"gameMiscSync", 0);
    engineAddTask(textMessageProcess, 123, (char *)"textMessageProcess", 0);
    engineAddTask(commProcess, 124, (char *)"commProcess", 0);
    coreLoadingScreenRunning = 1;           // so that nobody starts it
    gstart = glistp = drawn;                // some levels draw a little while they load
    levelName[0x51] = 0;
    levelName[0xF2] = 0;
    strcpy(levelName, level);
    levelName[0x50] = -1;
    frameNm = 0;
    if (gameCam)
        gameCam->Reset(1, 1);               // with the middle one of the three distances, as gameLoop() begins
    startNewWorld();
    scriptRun();
    enumerateAlivePlayers();
    P_Clear();
    coreLoading = 0;
    coreLoadingScreenRunning = 0;
    frameNm = 0;
    if (draws)
        worldDrawEnable = 1;
}

extern "C" void gameFrame(const PadBytes *bytes)
{
    gstart = glistp = drawn;
    padProcessData(&pad[0], (padUnprocessedData *)bytes, &stateData[0]);
    coreGameStep(1, 0);
    animFrame();
    cdProcess();
    drawFrameNm++;
}

void engineFrameStart(unsigned int color, bool noSlide);
void engineRunTasks(int mask, int which);
void texProcessLoad(int page);
void texProcessDecompress();
namespace item { void picProcess(); }
extern int coreClearColor;

extern "C" void beginDrawnFrame() { engineFrameStart(coreClearColor, false); }

extern "C" void drawnFrame(const PadBytes *bytes)
{
    padProcessData(&pad[0], (padUnprocessedData *)bytes, &stateData[0]);
    for (int i = 0; i < 4; i++)
        pad[i].timeout = 30;                // the controller answers, or a message covers the picture
    coreGameStep(1, 0);
    animFrame();
    engineRunTasks(0, 1);
    cdProcess();
    texProcessLoad(-1);
    item::picProcess();
    texProcessDecompress();
    drawFrameNm++;
}

struct _drawRecord {            // as in drawaddtolist.cpp
    unsigned int tag;
    int flags;
    _texture *texture;
    _drawRecord *next;
};
extern _drawRecord *drawHead[2][8];
extern _worldHeader *world;
extern int writeBuffer, texturesAreLoading;
extern int textureBufferStart asm("_textureBufferStartAddress_0048695C");

extern "C" int seeRecord(int number, RecordSeen *s)
{
    for (int list = 0; list < 8; list++)
        for (_drawRecord *r = drawHead[writeBuffer ^ 1][list]->next; r; r = r->next)
            if (!number--) {
                s->tag = r->tag, s->flags = r->flags, s->list = list;
                s->texture = r->texture ? (unsigned)((char *)r->texture - gameMemory) : 0;
                return 1;
            }
    return 0;
}

extern "C" void seeDrawing(DrawState *s)
{
    s->listBytes = (char *)glistp - (char *)gstart;
    s->texturesLoading = texturesAreLoading;
    s->asyncRandom = asyncRandState;
    s->alwaysLoaded = texturePageLoc[LEVEL_PAGES] ? (unsigned)(texturePageLoc[LEVEL_PAGES] - gameMemory) : 0;
    s->pages = world && world->segmentCache ? (unsigned)((char *)(void *)world->segmentCache - gameMemory) : 0;
    s->random = eRandState, s->syncRandom = syncRandState;
    s->texturePlace = textureBufferStart;
}

extern "C" int seeCreature(void *object, CreatureSeen *s)
{
    Creature *c = (Creature *)(GameObject *)object;
    if (!(c->flags & 0x20))
        return 0;
    s->hitPoints = c->hitPoints;
    s->damageTaken = c->damageTaken;
    s->state = c->state;
    s->stateTimer = c->stateTimer;
    s->slots = c->animation.count;
    for (int i = 0; i < s->slots && i < 8; i++) {
        s->position[i] = c->animation.slots[i].position;
        s->weight[i] = c->animation.slots[i].weightIn;
    }
    return 1;
}

extern "C" const unsigned char *playerRecord(int *size)
{
    *size = sizeof(PlayerGold);
    return (const unsigned char *)&player[0];
}

void objectUpdateInGrid(GameObject *o);
short iatan2(float y, float x);
float icos(int a);
float isin(int a);
// The `number`th of the living enemies in the grid's order (they come round again): the player gets a place in front of it, on its side, and looks at it.
extern "C" int nextFight(Spot *s, unsigned number)
{
    Creature *me = player[0].creature;
    if (!me)
        return 0;
    for (int round = 0; round < 2; round++) {
        unsigned n = 0;
        for (int k = 0; k < 120 * 120; k++) {
            for (__listNode *l = objectGrid[k / 120][k % 120].first; l; l = l->next) {
                GameObject *o = (GameObject *)l->object;
                if (!o || (o->flags & 0x60) != 0x20 || (o->flags & 0x8008))
                    continue;
                Creature *c = (Creature *)o;
                if (c->hitPoints <= 0 || !c->isEnemy(me))
                    continue;
                if (n++ != number)
                    continue;
                s->x = c->pos.x + icos(c->heading) * 30.0f;
                s->y = c->pos.y + isin(c->heading) * 30.0f;
                s->z = c->pos.z;
                s->heading = c->heading + 0x8000;
                s->hp = 400.0f;
                return 1;
            }
        }
        if (!n)
            return 0;
        number %= n;
    }
    return 0;
}

extern "C" void movePlayer(const Spot *s)
{
    Creature *me = player[0].creature;
    me->pos = Point3(s->x, s->y, s->z);
    me->heading = s->heading;
    player[0].hp = s->hp;
    objectUpdateInGrid(me);
}

// ---------------------------------------------------------------- a level behind the start screen
void gameInit();
void gameLoop();
void lumpClear(int level);
extern int gameBailFromGameLoop;
extern Matrix34 worldCameraMatrix;
extern float worldScrz;

extern "C" void showLevel(const char *name)
{
    gameInit();
    lumpClear(5);
    nmPlayers = gamePlayersPresent = 0;
    gameDifficulty = 1;
    strcpy(levelName, name);
    levelName[0x50] = -1;
    gameLoop();
}
void engineRemoveTask(void (*task)());
void mcHeartBeatRun();
void mcHeartBeat();
void HUDRunFrame();
void HUDDrawFrame();
void runDialog();
void drawDialog();
void inventoryFrameRun();
void inventoryFrameDraw();
void textMessageDraw();
void debugCheckForPauseMenuStart();
void helpMessageFrame();
void cutRunFrameTask();
void cutDrawFrame();
extern int gamePause;
extern char hudNoController, particlesPaused, helpMessageOn;
// Nobody is asked anything, nothing is written over the picture, and no scene begins; that there is no controller stops nothing
extern "C" void onlyLevel()
{
    gamePause = 0, hudNoController = 0, particlesPaused = 0, helpMessageOn = 0;
    void (*const without[])() = {mcHeartBeatRun, mcHeartBeat, HUDRunFrame, HUDDrawFrame, runDialog, drawDialog, inventoryFrameRun, inventoryFrameDraw, textMessageProcess, textMessageDraw,
                                 commProcess, gameMiscTaskSync, debugCheckForPauseMenuStart, helpMessageFrame, cutRunFrameTask, cutDrawFrame};
    for (unsigned i = 0; i < sizeof without / sizeof *without; i++)
        engineRemoveTask(without[i]);
}
extern "C" void endShownLevel() { gameBailFromGameLoop = 1; }

static FlameSeen *flames;
static int flameCount, flameMost;
static void flame(const ObjectSeen *s)
{
    // the ones of paper that hang below the bridges are scenery with names like "lampb"
    const bool lamp = strstr(s->type, "Lantern") || (s->name && !strncmp(s->name, "lamp", 4));
    if (flameCount >= flameMost || (!lamp && !strstr(s->type, "Torch")))
        return;
    GameObject *o = (GameObject *)s->object;
    const Point3 p = o->pos;
    const float *m = worldCameraMatrix.m;
    const float x = m[0] * p.x + m[3] * p.y + m[6] * p.z + m[9], y = m[1] * p.x + m[4] * p.y + m[7] * p.z + m[10], z = m[2] * p.x + m[5] * p.y + m[8] * p.z + m[11];
    if (z < 18.0f)
        return;
    FlameSeen f = {0.5f + worldScrz * x / z / 1280.0f, 0.5f + worldScrz * y / z * 0.46666664f / 448.0f, z, lamp, o};
    flames[flameCount++] = f;
}
extern "C" int seeFlames(FlameSeen *to, int most)
{
    flames = to, flameCount = 0, flameMost = most;
    visitObjects(flame);
    return flameCount;
}

// For collecting textures: the n-th place of a flight over the level, which visits every cell that has textures of its own. false: that was all
extern _worldHeader *world;
extern short texmapstart, texmapend, texmap[0xC80];
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
extern "C" bool flight(long n, int steps, float *at)
{
    if (!world)
        return false;
    for (int c = 0; c <= texmapend - texmapstart && c < 0xC80; c++) {
        if (texmap[c] < world->firstPage || texmap[c] > world->lastPage || world->pages[texmap[c] - world->firstPage].size == 0)
            continue;
        if (n >= steps * steps) {
            n -= steps * steps;
            continue;
        }
        const int cell = texmapstart + c;
        at[0] = (float(cell % 100 - 50) + (float(n % steps) + 0.5f) / float(steps)) * world->segmentSize;
        at[1] = (float(cell / 100 - 50) + (float(n / steps) + 0.5f) / float(steps)) * world->segmentSize;
        at[2] = player[0].creature ? player[0].creature->pos.z : 0;
        return true;
    }
    return false;
}

// How much there is: cells of the level with textures of their own, and the bytes of these in the level's file
extern "C" void flightSize(int *cells, long *bytes)
{
    *cells = 0, *bytes = 0;
    for (int c = 0; world && c <= texmapend - texmapstart && c < 0xC80; c++)
        if (texmap[c] >= world->firstPage && texmap[c] <= world->lastPage && world->pages[texmap[c] - world->firstPage].size)
            ++*cells, *bytes += world->pages[texmap[c] - world->firstPage].size;
}

// Is this one of the level's own textures, which it loads by places? There are gigabytes of those
extern int texturePageBlock[PAGE_SLOTS];
extern "C" bool ofTheGround(const void *texture)
{
    for (int i = 0; world && i < PAGE_SLOTS; i++) {
        const int page = texturePageBlock[i];
        const char *p = texturePageLoc[i], *t = (const char *)texture;
        if (p && page >= world->firstPage && page <= world->lastPage && t >= p && t < p + world->pages[page - world->firstPage].size)
            return true;
    }
    return false;
}
