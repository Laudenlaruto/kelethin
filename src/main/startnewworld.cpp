// Unit main/startNewWorld: game startup and core loop helpers.
#include "../ptrint.h"
#include "pad.h"
#include "texture.h"
#include "launchinfo.h"
extern float coreInterfaceBrightness[4];
extern char cutMode;
void worldPlotRouteProcess(int);

void coreInterfaceFlare(int n)
{
    coreInterfaceBrightness[n] = 2.0f;
}

void plotRouteTask()
{
    if (cutMode != 0) {
        return;
    }
    worldPlotRouteProcess(0);
}

struct _texture;
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void *lumpFindResource(char *lump, char *name);
extern int frameNm;
extern char language;

// Shows the legal text picture for the current language over the legal screen; true once ten seconds have passed.
int displayLegalScreen()
{
    textureDrawColor((_texture *)lumpFindResource("plegal.lmp", "legalline.tex"), 0, 0, 3, 0x80808080);
    switch (language) {
    case 0:
    case 5:
        textureDrawColor((_texture *)lumpFindResource("plegal.lmp", "legallinebottom.tex"), 0, 0x100, 3, 0x80808080);
        break;
    case 1:
        textureDrawColor((_texture *)lumpFindResource("plegal.lmp", "legallinebottom_spanish.tex"), 0, 0x100, 3, 0x80808080);
        break;
    case 3:
        textureDrawColor((_texture *)lumpFindResource("plegal.lmp", "legallinebottom_french.tex"), 0, 0x100, 3, 0x80808080);
        break;
    case 4:
        textureDrawColor((_texture *)lumpFindResource("plegal.lmp", "legallinebottom_german.tex"), 0, 0x100, 3, 0x80808080);
        break;
    case 2:
        textureDrawColor((_texture *)lumpFindResource("plegal.lmp", "legallinebottom_italian.tex"), 0, 0x100, 3, 0x80808080);
        break;
    }
    if (frameNm > 600)
        return 1;
    return 0;
}

extern int skipIntro;
extern struct pad pad[4];

// Shows the studio logo; true once it has been up for five seconds or the first two pads pressed something.
int displaySOELogo()
{
    textureDrawColor((_texture *)lumpFindResource("soelogo.lmp", "soe_splash_url.tex"), 0xC0, 0x14A, 3, 0x80808080);
    textureDrawColor((_texture *)lumpFindResource("soelogo.lmp", "soe_splash.tex"), 0x40, 0x32, 3, 0x80808080);
    if (frameNm >= 0x12D)
        return 1;
    if (pad[0].pressed | pad[1].pressed) {
        skipIntro = 1;
        return 1;
    }
    return 0;
}

struct Menu;
struct Font;
extern Menu languageMenu[];
extern Font *defaultFont;
extern char language;
void menuDraw(int x, int y, Menu *menu, unsigned color, unsigned selColor, Font *font, _texture *tex, int sel);
int menuRun(Menu *menu, struct pad *p, int *sel);

// Draws the language menu and runs it; true once a language is picked with the confirm button on the first two pads.
int runLanguageMenu()
{
    unsigned n;
    textureDrawColor((_texture *)lumpFindResource("langmenu.lmp", "langmenu.tex"), 0, 0, 0, 0x80808080);
    menuDraw(0x140, 0x162, languageMenu, 0x80464646, 0x80408080, defaultFont, (_texture *)lumpFindResource("hud.lmp", "menulong.tex"), 0);
    n = menuRun(languageMenu, 0, 0);
    if ((pad[0].pressed | pad[1].pressed) & 0x40) {
        switch (n) {
        case 0:
            language = 0;
            break;
        case 1:
            language = 3;
            break;
        case 2:
            language = 4;
            break;
        case 3:
            language = 1;
            break;
        case 4:
            language = 2;
            break;
        }
        return 1;
    }
    return 0;
}

// Shows the SB logo; true once it has been up for five seconds or one of the first two pads pressed something.
int displaySBLogoScreen()
{
    textureDrawColor((_texture *)lumpFindResource("sblogo.lmp", "snowlogo.tex"), 0, 0, 3, 0x80808080);
    if (frameNm >= 0x12D)
        return 1;
    if (pad[0].pressed | pad[1].pressed) {
        skipIntro = 1;
        return 1;
    }
    return 0;
}

void mcHeartBeat();
extern int gameBailFromGameLoop;
extern char MC_KickProtect;

int mcProcess()
{
    mcHeartBeat();
    return gameBailFromGameLoop != 0;
}

int mcProcessKick()
{
    mcHeartBeat();
    return MC_KickProtect == 0;
}

extern "C" int strcmp(const char *a, const char *b);

// The argument that equals key, or (when wantNext) the one after it; 0 when absent.
char *findArg(int argc, char **argv, char *const key, bool wantNext)
{
    for (int i = 1; i < argc; i++) {
        if (strcmp(key, argv[i]) == 0) {
            if (wantNext) {
                if (i < argc - 1)
                    return argv[i + 1];
                return 0;
            }
            return argv[i];
        }
    }
    return 0;
}

extern char netNetworkMode;
extern int gameControlPaused;
extern int gameControlDontResetPause;
extern int frontEndRunning;
extern int nmPlayers;
extern int gamePlayersPresent;
extern int coreLoading;
void engineRunTasks(int a, int b);
int gameIsPaused();
void enumerateAlivePlayers();
void gameCheckForDeathScreen();
void padRunFrame();

// Runs the game for n frames, keeping the pads' fresh presses out of the frames after the first and counting the pause down.
void coreGameStep(int n, int unused)
{
    int saved0[4];
    int saved1[4];
    gameControlPaused = (netNetworkMode != 0) ? 0 : gameControlPaused;
    for (int i = 0; i < 4; i++) {
        saved0[i] = pad[i].pressed;
        saved1[i] = pad[i].repeat;
    }
    if (n > 0) {
        int cnt = n;
        do {
            engineRunTasks(1, -1);
            if (netNetworkMode == 0) {
                if (gameIsPaused() == 0) {
                    if (coreLoading == 0)
                        frameNm++;
                }
            }
            for (int k = 0; k < 4; k++) {
                pad[k].pressed = 0;
                pad[k].repeat = 0;
            }
            enumerateAlivePlayers();
            gameCheckForDeathScreen();
            if (gamePlayersPresent != 0 && frontEndRunning == 0 && nmPlayers > 0) {
                int c = nmPlayers;
                do {
                } while (--c != 0);
            }
            cnt--;
            padRunFrame();
        } while (cnt != 0);
    }
    if (gameControlPaused > 0 && gameControlDontResetPause == 0) {
        int v = gameControlPaused;
        if (!((pad[0].buttons & 0xFF0FFFFF) || (pad[1].buttons & 0xFF0FFFFF) || (pad[2].buttons & 0xFF0FFFFF)
              || (pad[3].buttons & 0xFF0FFFFF)))
            gameControlPaused = 0;
        else
            gameControlPaused = v - 1;
    }
    for (int j = 0; j < 4; j++) {
        pad[j].pressed = saved0[j];
        pad[j].repeat = saved1[j];
    }
}

extern int coreClearColor;
extern char supersampleMode;
void engineSetDisplayDisable(int mode);
void engineFrameStart(unsigned int clearColor, bool wait);
void engineFrameEnd(bool wait);
void padProcess();
void cdProcess();
void soundFrame();
void soundResetStream(int stream);
void gameClear(int mode);
void lumpClear(int level);

// Runs frames until the callback (when given) returns nonzero, then clears the game and the lumps.
void simpleDrawLoop(int (*callback)())
{
    int done;
    frameNm = 0;
    engineSetDisplayDisable(2);
    done = 0;
    supersampleMode = 1;
    do {
        engineFrameStart(coreClearColor, false);
        padProcess();
        if (callback != 0)
            done = callback();
        cdProcess();
        if (gameControlPaused > 0) {
            if (!(pad[0].buttons & 0xFF0FFFFF) && !(pad[1].buttons & 0xFF0FFFFF))
                gameControlPaused--;
        }
        frameNm++;
        engineFrameEnd(false);
        soundFrame();
    } while (done == 0);
    gameClear(1);
    engineSetDisplayDisable(1);
    soundResetStream(0);
    soundResetStream(1);
    soundResetStream(2);
    lumpClear(1);
}

// simpleDrawLoop without the clean-up afterwards.
void subDrawLoop(int (*callback)())
{
    int done;
    frameNm = 0;
    engineSetDisplayDisable(2);
    done = 0;
    supersampleMode = 1;
    do {
        engineFrameStart(coreClearColor, false);
        padProcess();
        if (callback != 0)
            done = callback();
        cdProcess();
        if (gameControlPaused > 0) {
            if (!(pad[0].buttons & 0xFF0FFFFF) && !(pad[1].buttons & 0xFF0FFFFF))
                gameControlPaused--;
        }
        frameNm++;
        engineFrameEnd(false);
        soundFrame();
    } while (done == 0);
    engineSetDisplayDisable(1);
}

void MC_Configure();

void prepareMemoryCard()
{
    MC_Configure();
    simpleDrawLoop(mcProcess);
}

extern "C" void scePrintf(const char *fmt, ...);
extern "C" int sceSifSearchModuleByName(const char *);
extern "C" int sceSifStopModule(int, int, int, void *);
extern "C" int sceSifUnloadModule(int);
// Retail keeps nothing of this function but a frame of 16 bytes, calls it all the same instead of expanding it (so it was long), and still has its text
// "Kill the module %x\n" in front of launchSRS's: a block that is switched off. What it looked like otherwise is a guess.
static const int killModules = 0;

void rejectForeignModules()
{
    if (killModules) {
        int result;
        for (int id = 0; id < 256; id++) {
            if (id == sceSifSearchModuleByName("libsd"))
                continue;
            if (id == sceSifSearchModuleByName("sdrdrv"))
                continue;
            if (id == sceSifSearchModuleByName("usbd"))
                continue;
            if (id == sceSifSearchModuleByName("lgkbm"))
                continue;
            if (id == sceSifSearchModuleByName("lgaud"))
                continue;
            if (id == sceSifSearchModuleByName("inet"))
                continue;
            if (id == sceSifSearchModuleByName("netcnf"))
                continue;
            if (id == sceSifSearchModuleByName("visounddriver"))
                continue;
            scePrintf("Kill the module %x\n", id);
            sceSifStopModule(id, 0, 0, &result);
            sceSifUnloadModule(id);
        }
    }
}

extern int loadThreadID;
extern char coreLoadingScreenRunning;
extern volatile unsigned char loadingScreenRequestExit;     // the loading thread waits for it
extern "C" int ReferThreadStatus(int id, void *info);

extern int engineDisplayDisable;
extern int drawFrameNm;
extern _texture titleloadTexCopy;
extern _texture blackoutTexCopy;
extern _texture foregrndTexCopy[2];
extern _texture scrollmapTexCopy[2];
int texNormalizedWidth(_texture *tex);
int texNormalizedHeight(_texture *tex);
void textureDrawFloat(_texture *t, float x, float y, int a, unsigned int color, float sx, float sy);
void textureDrawSuperColor(_texture *t, int x, int y, int a, unsigned int color, int x1, int y1, int x2, int y2, char flipU,
                           char flipV);

struct LinkIncluded {
    char pad[0x48];
    virtual ~LinkIncluded();
};
extern LinkIncluded player[];
extern "C" {
int sceGsSwapDBuffDc(int, int);
int sceGsSetDefDBuffDc(int, int, int, int, int, int, int);
int sceSifRebootIop(int);
int sceSifSyncIop(void);
int sceCdPowerOff(int);
int sceCdReadClock(int);
int sceLibnetHtonl(int);
double log10(double);
int sceScfGetLocalTimefromRTC(int);
int __fixsfdi(void);
int fileno(int);
int __srget(int);
}

// Never called: references the SDK and libc entry points so the linker keeps them.
#ifndef FAYDARK_PC               // never called: it only brings functions into the PS2's program that its engine needs
void extraSrsLinkIncluder()
{
    LinkIncluded *p = player;
    delete[] p;
    sceGsSwapDBuffDc(0, 0);
    sceGsSetDefDBuffDc(0, 0, 0, 0, 0, 0, 0);
    sceSifRebootIop(0);
    sceSifSyncIop();
    sceCdPowerOff(0);
    sceCdReadClock(0);
    sceLibnetHtonl(0);
    sceLibnetHtonl(0);
    log10(0.0);
    sceScfGetLocalTimefromRTC(0);
    __fixsfdi();
    fileno(0);
    __srget(0);
}
#endif

extern "C" void exit(int status);
struct CharNameTable;
extern const CharNameTable D_0047AEA0;
extern char *raceNames[] asm("raceNames.1194");
extern int playerRace[] asm("playerRace.1193");
extern int gameDifficulty;
void playerInit(int slot, int race, char *name, signed char a, signed char b, signed char c, signed char d, char *e);

struct CharNameTable {
    char *name[4];
};

// Picks the race of the first player from "--char <race>" ("--female" for the second sprite set) and starts the players.
void initChars(int argc, char **argv)
{
    if (netNetworkMode == 0)
        nmPlayers = 2;
    gameDifficulty = 1;
    if (findArg(argc, argv, "--char", true) != 0) {
        char *want = findArg(argc, argv, "--char", true);
        int i = 0;
        while (raceNames[i] != 0) {
            if (strcmp(want, raceNames[i]) == 0) {
                playerRace[0] = i * 2;
                if (findArg(argc, argv, "--female", false) != 0)
                    playerRace[0]++;
                break;
            }
            i++;
        }
        if (raceNames[i] == 0) {
            for (int k = 0; raceNames[k] != 0; k++) {
            }
            exit(-1);
        }
    }
    int classes[10] = {0, 5, 0, 0, 0, 0, -1, -1, -1, 0};
    CharNameTable names = D_0047AEA0;
    for (int p = 0; p < nmPlayers; p++)
        playerInit(p, playerRace[p], names.name[p], (signed char)classes[playerRace[p]], 1, -1, 0, 0);
}

// Body of the loading-screen thread: draws the title, the black bars and the two scrolling layers until asked to exit.
#ifdef FAYDARK_PC               // port/platform/host.cpp draws a frame of it now and then while the level is read
void loadThreadMain(void *arg);
void loadingScreenFrame()
{
    {
#else
void loadThreadMain(void *arg)
{
    engineDisplayDisable = 4;
    while (!loadingScreenRequestExit) {
#endif
        engineFrameStart(0x80000000, true);
        textureDrawColor(&titleloadTexCopy, 0x140 - texNormalizedWidth(&titleloadTexCopy) / 2,
                         0xC2 - texNormalizedHeight(&titleloadTexCopy) / 2, 6, 0x80808080);
        textureDrawColor(&blackoutTexCopy, 0, 0xE0 - texNormalizedHeight(&blackoutTexCopy) / 2, 6, 0x80808080);
        textureDrawSuperColor(&blackoutTexCopy, 0x140, 0xE0 - texNormalizedHeight(&blackoutTexCopy) / 2, 6, 0x80808080,
                              0x141, 0, 0x282, 0x1BF, 1, 0);
        for (int i = 0; i < 2; i++) {
            int x = i * foregrndTexCopy[0].width * 2 - drawFrameNm % 0x5F0 + 0x280;
            if (x >= -foregrndTexCopy[i].width * 2 && x <= 0x280)
                textureDrawFloat(&foregrndTexCopy[i & 1], x, 0xE0 - foregrndTexCopy[0].height / 2, 6, 0x80808080, 2.0f,
                                 0.99f);
        }
        int q = drawFrameNm * 100 / 0x8C;
        int n = q / 0x280;
        for (int x = -(q % 0x280); x < 0x280; x += 0x280) {
            textureDrawFloat(&scrollmapTexCopy[n & 1], x, 0xE0 - scrollmapTexCopy[n & 1].height / 2, 6, 0x80808080, 2.0f,
                             0.99f);
            n++;
        }
        engineFrameEnd(true);
    }
#ifndef FAYDARK_PC
    engineSetDisplayDisable(1);
#endif
}

extern char levelName[];
extern "C" char *strcpy(char *a, const char *b);
extern "C" int sprintf(char *buf, const char *fmt, ...);
extern "C" void scePrintf(const char *fmt, ...);
void _engineCheckStack(const char *file, int line);

#include "sdk.h"
extern unsigned int eRandState;
extern int loadFrames;
extern int drawSizeOverEnable;
extern ThreadParam loadThreadParam;
extern char loadStack[];
extern "C" int sprintf(char *buf, const char *fmt, ...);
extern "C" int CreateThread(ThreadParam *param);
extern "C" int StartThread(int thread, void *arg);
void *lumpLoad(char *name);
void lumpUnload(void *lump);
void drawListClear();

// Starts the loading-screen thread: loads a random loadN.lmp, copies its textures out of the lump and draws them for three
// frames so they are resident, then starts the thread that animates them.
// The thread's gp, read in assembly as retail does (tools/fakematch_exceptions.txt).
inline void *getGp()
{
    void *gp;
#ifdef FAYDARK_PC
    gp = 0;                     // PC64: only the PS2's threads need it
#else
    asm volatile("add %0, $0, $28" : "=r"(gp));
#endif
    return gp;
}

void coreStartLoadingScreen()
{
    char name[0x50];
    void *lump;
    if (coreLoadingScreenRunning)
        return;
    loadFrames = 0;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    sprintf(name, "load%d.lmp", (eRandState >> 16) % 5);
    lump = lumpLoad(name);
    _texture *title;
    switch (language) {
    case 4:
        title = (_texture *)lumpFindResource(name, "titleloadgr.tex");
        break;
    case 3:
        title = (_texture *)lumpFindResource(name, "titleloadfr.tex");
        break;
    case 2:
        title = (_texture *)lumpFindResource(name, "titleloadit.tex");
        break;
    case 1:
        title = (_texture *)lumpFindResource(name, "titleloadsp.tex");
        break;
    default:
        title = (_texture *)lumpFindResource(name, "titleload.tex");
        break;
    }
    _texture *scrollmap = (_texture *)lumpFindResource(name, "scrollmap.tex");
    _texture *scrollmapb = (_texture *)lumpFindResource(name, "scrollmapb.tex");
    _texture *blackout = (_texture *)lumpFindResource(name, "blackout.tex");
    _texture *foregrnd = (_texture *)lumpFindResource(name, "foregrnd.tex");
    _texture *foregrndb = (_texture *)lumpFindResource(name, "foregrndb.tex");
    drawSizeOverEnable = 0;
    engineDisplayDisable = 4;
    for (int n = 0; n < 3; n++) {
        engineFrameStart(0x80000000, true);
        textureDrawColor(title, 0, 0, 6, 0x80606060);
        textureDrawColor(scrollmap, 0, 0, 6, 0x80606060);
        textureDrawColor(scrollmapb, 0, 0, 6, 0x80606060);
        textureDrawColor(blackout, 0, 0, 6, 0x80606060);
        textureDrawColor(foregrnd, 0, 0, 6, 0x80606060);
        textureDrawColor(foregrndb, 0, 0, 6, 0x80606060);
        titleloadTexCopy = *title;
        scrollmapTexCopy[0] = *scrollmap;
        scrollmapTexCopy[1] = *scrollmapb;
        blackoutTexCopy = *blackout;
        foregrndTexCopy[0] = *foregrnd;
        foregrndTexCopy[1] = *foregrndb;
        engineFrameEnd(false);
    }
    drawSizeOverEnable = 1;
    drawListClear();
    lumpUnload(lump);
    if (loadThreadID == -1) {
        loadThreadParam.entry = loadThreadMain;
        loadThreadParam.stack = loadStack;
        loadThreadParam.stackSize = 0x2000;
        loadThreadParam.gpReg = getGp();
        loadThreadParam.initPriority = 5;
        loadThreadID = CreateThread(&loadThreadParam);
    }
    coreLoadingScreenRunning = 1;
    loadingScreenRequestExit = 0;
    StartThread(loadThreadID, 0);
}

// Asks the loading-screen thread to exit and waits until it is dormant (status 0x10).
void coreEndLoadingScreen(void)
{
    int status;
    loadingScreenRequestExit = 1;
    do {
        status = ReferThreadStatus(loadThreadID, 0);
    } while (status != 0x10);
    coreLoadingScreenRunning = 0;
}

extern Font *mediumFont;
extern Font *smallFont;
extern _texture *haloTexture1, *haloTexture2, *haloTexture3, *haloTexture4, *haloTexture5, *haloTexture6, *haloTexture7, *haloTexture8;
extern int worldWaterBumpSpeed;
extern char netInitState;
extern char fromSRS;
extern char coreLaunchSRS;
extern char fromSRSButEnteringGame;
extern "C" void __main();
extern "C" int sceSifQueryMaxFreeMemSize();
extern "C" int sceSifQueryTotalFreeMemSize();
void engineInit(float f);
void cutInitNet();
void commInitNet();
void DLG_InitNet();
void hudInitNet();
void inventoryInitNet();
void textInitNet();
void shopInitNet();
void MC_Init(int mode);
void DLG_Init();
void gameobjInit();
void gameBoot();
void gameInit();
void debugCheckForPauseMenuStart();
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void enginePrintTasks();
void *lumpLoad(char *name);
void lumpLock(int level);
void engineSetScreenColor(int r, int g, int b, int a);
void frontEndInit(int mode);
void frontEndStartInNetMenu();
void gameLoop();
void netFree(bool full);
void launchSRS();
void initChars(int argc, char **argv);
namespace item {
void picInit();
}
struct Snw9 {
    char c[9];
};

extern "C" {

struct mallinfo mallinfo();
int sscanf(const char *, const char *, ...);
int sceSifSearchModuleByName(const char *);
int sceSifStopModule(int, int, int, void *);
int sceSifUnloadModule(int);
int sceMcInit();
}
void *memAlloc(int size, char *tag);
void memFree(void *p);
void memSetMark(int group);
void memClearMark(int group);
void memDeleteMarked(int group);
void memScrambleFree();
void cdLoad(char *name, void *dst, int a, int b);
void engineClear();
void engineRestore();
void soundSleep();
void soundRestore(bool b);
void keyboardFree();
void keyboardRestart();
void textureFreeCacheBuffer();
void textureAllocateCacheBuffer();
void MC_Reset();
void __assert(const char *file, unsigned line, const char *expr, int x);
unsigned short *textGetString(char *key);
void ustrcpy(char *dst, unsigned short *src);
int srs_main(const char *, int *, int *, char **, int *, int *, char **, int *, bool, const char *, const char *, int);
void rejectForeignModules();
extern char coreBeenInSRS;
extern signed char enableMallocWrapper;
extern char MC_ProtectRamSlot;
extern char netInterfaceIsUp;
extern char adler32[];
extern char _srsstart[];               // where the engine's module starts (config/extra.ld: retail's name for the address of adler32)
extern char _srsend[];
extern void (*_srsctorsstart[])();
extern void (*_srsctorsend[])();

// The return address register, read in assembly as retail does (move a3,ra at 0x002D0260), as in sound.cpp.
inline int getRa()
{
    int ra;
#ifdef FAYDARK_PC
    ra = 0;                     // PC64: the caller's address, which only the messages show
#else
    asm volatile("move %0,$31" : "=r"(ra));
#endif
    return ra;
}

#define assert(e, line) if (!(e)) __assert("core.cc", line, #e, getRa())

// Leaves for the lobby program: frees what it can, loads srs.bin where it wants to be (after a block of memory was found that covers the place), runs it,
// takes over who plays with whom, and brings the engine back.
void launchSRS()
{
    coreBeenInSRS = 1;
    lumpClear(0x32);
    coreLaunchSRS = 0;
    char *temp;
    int blanketSize = 0x400000;
    for (;;) {
        temp = (char *)memAlloc(blanketSize, "srs's protective blanket");
#ifndef FAYDARK_PC               // the messages hold this very text; and there is no engine to load
        assert((int)temp<=(int)&_srsstart, 0x916);
#endif
        if ((ptrint)temp + blanketSize > (ptrint)&_srsend)
            break;
        memFree(temp);
        blanketSize += 0x40000;
    }
#ifndef FAYDARK_PC
    assert(int(temp)+blanketSize>(int)&_srsend, 0x91D);
#endif
    cdLoad("srs.bin", &_srsstart, 0, 0);
    engineClear();
    scePrintf("preSoundSleep IOP %dk %dk\n", (unsigned)sceSifQueryMaxFreeMemSize() >> 10, (unsigned)sceSifQueryTotalFreeMemSize() >> 10);
    soundSleep();
    scePrintf("postSoundSleep IOP %dk %dk\n", (unsigned)sceSifQueryMaxFreeMemSize() >> 10, (unsigned)sceSifQueryTotalFreeMemSize() >> 10);
    keyboardFree();
    textureFreeCacheBuffer();
    scePrintf("presrs IOP %dk %dk\n", (unsigned)sceSifQueryMaxFreeMemSize() >> 10, (unsigned)sceSifQueryTotalFreeMemSize() >> 10);
    enableMallocWrapper = 1;
    memSetMark(0);
    scePrintf("run constructors\n");
    void (**ctor)() = _srsctorsstart;
    void (**end)() = _srsctorsend;
    while (ctor != end)
        (*ctor++)();
    struct mallinfo before = mallinfo();
    int mode = 1;
    char peer0[0x20], peer1[0x20], peer2[0x20], peer3[0x20];
    char *peers[4] = {peer0, peer1, peer2, peer3};
    char local0[0x20], local1[0x20], local2[0x20], local3[0x20];
    char *locals[4] = {local0, local1, local2, local3};
    int peerPorts[4];
    int localPorts[4];
    int count = 4;
    if (netGameLaunchInfo.flags & 1)
        mode = 1;
    else
        mode = 2;
    int me = 0;
    char title[0x50];
    ustrcpy(title, textGetString(netGameLaunchInfo.hostRace));
    scePrintf("go go srs!\n");
    int ret = srs_main(netGameLaunchInfo.title, &mode, &count, peers, peerPorts, &me, locals, localPorts, netInterfaceIsUp == 0,
                       netGameLaunchInfo.hostName, title, netGameLaunchInfo.hostLevel);
    scePrintf("a!\n");
    engineDisplayDisable = 10000;
    int i;
    if (ret == 100) {
        netGameLaunchInfo.numPeers = count;
        for (int k = 0; k < count; k++) {
        }
        netGameLaunchInfo.peerIndex = me;
        for (i = 0; i < count; i++) {
            unsigned int a, b, c, d;
            sscanf(peers[i], "%d.%d.%d.%d", &a, &b, &c, &d);
            netGameLaunchInfo.addrA[i][0] = a;
            netGameLaunchInfo.addrA[i][1] = b;
            netGameLaunchInfo.addrA[i][2] = c;
            netGameLaunchInfo.addrA[i][3] = d;
            netGameLaunchInfo.word128[i] = peerPorts[i];
            int n = sscanf(locals[i], "%d.%d.%d.%d", &a, &b, &c, &d);
            netGameLaunchInfo.addrB[i][0] = a;
            netGameLaunchInfo.addrB[i][1] = b;
            netGameLaunchInfo.addrB[i][2] = c;
            netGameLaunchInfo.addrB[i][3] = d;
            if (n == 4)
                netGameLaunchInfo.word138[i] = localPorts[i];
            else
                netGameLaunchInfo.word138[i] = peerPorts[i];
        }
    }
    scePrintf("b!\n");
    int module = sceSifSearchModuleByName("visounddriver");
    if (module >= 0) {
        int result;
        sceSifStopModule(module, 0, 0, &result);
        sceSifUnloadModule(module);
    }
    scePrintf("c!\n");
    scePrintf("postsrs IOP %dk %dk\n", (unsigned)sceSifQueryMaxFreeMemSize() >> 10, (unsigned)sceSifQueryTotalFreeMemSize() >> 10);
    enableMallocWrapper = 0;
    memClearMark(0);
    memDeleteMarked(0);
    memFree(temp);
    memScrambleFree();
    struct mallinfo after = mallinfo();
    textureAllocateCacheBuffer();
    keyboardRestart();
    engineRestore();
    soundRestore(true);
    if (ret != 100) {
        frontEndInit(0);
        rejectForeignModules();
        netInterfaceIsUp = 0;
    } else {
        netInterfaceIsUp = 1;
        fromSRSButEnteringGame = 1;
        MC_ProtectRamSlot = 1;
    }
    fromSRS = 1;
    sceMcInit();
    lumpLoad("fx.lmp");
    haloTexture2 = (_texture *)lumpFindResource("fx.lmp", "halo2.tex");
    haloTexture3 = (_texture *)lumpFindResource("fx.lmp", "halo3.tex");
    haloTexture4 = (_texture *)lumpFindResource("fx.lmp", "halo4.tex");
    haloTexture5 = (_texture *)lumpFindResource("fx.lmp", "wisphalo.tex");
    haloTexture6 = (_texture *)lumpFindResource("fx.lmp", "halo5.tex");
    haloTexture7 = (_texture *)lumpFindResource("fx.lmp", "halo7.tex");
    lumpLock(0x32);
    MC_Reset();
    for (int k = 0; k < 4; k++)
        pad[k].timeout = 120;
}

// Boots the engine and the game state, shows the logos, then loops: front end, game, and the occasional trip to SRS.
#ifdef FAYDARK_PC
extern const char *host_level;      // port/platform/host.cpp
extern void (*host_title)();
extern int host_players, host_race;
extern bool (*host_slot)(char *to, int size);
#define main gameMain          // port/app has the program's own
#endif
int main(int argc, char **argv)
{
    engineInit(0.99999999f);
    _engineCheckStack("core.cc", 0xA58);
    levelName[0] = 0;
    levelName[0x51] = 0;
    levelName[0xF2] = 0;
    cutInitNet();
    commInitNet();
    DLG_InitNet();
    hudInitNet();
    inventoryInitNet();
    textInitNet();
    shopInitNet();
    item::picInit();
    MC_Init(0);
    MC_Configure();
    scePrintf("postMC %dk %dk\n", (unsigned)sceSifQueryMaxFreeMemSize() >> 10, (unsigned)sceSifQueryTotalFreeMemSize() >> 10);
    DLG_Init();
    gameobjInit();
    gameBoot();
    gameInit();
    strcpy(levelName, "faydark2");
    levelName[0x50] = -1;
    engineAddTask(debugCheckForPauseMenuStart, 0x6E, "warpMenu", 0);
    enginePrintTasks();
    lumpLoad("mouth.lmp");
    lumpLoad("font.lmp");
    defaultFont = (Font *)lumpFindResource("font.lmp", "gamefonta.fnt");
    mediumFont = (Font *)lumpFindResource("font.lmp", "gamefontmed.fnt");
    smallFont = (Font *)lumpFindResource("font.lmp", "gamefontsmall.fnt");
    lumpLoad("gtext.lmp");
    lumpLoad("interfac.lmp");
    lumpLock(0x64);
    lumpLoad("fx.lmp");
    lumpLock(0x32);
    haloTexture1 = (_texture *)lumpFindResource("engine.lmp", "halo1.tex");
    haloTexture2 = (_texture *)lumpFindResource("fx.lmp", "halo2.tex");
    haloTexture3 = (_texture *)lumpFindResource("fx.lmp", "halo3.tex");
    haloTexture4 = (_texture *)lumpFindResource("fx.lmp", "halo4.tex");
    haloTexture5 = (_texture *)lumpFindResource("fx.lmp", "wisphalo.tex");
    haloTexture6 = (_texture *)lumpFindResource("fx.lmp", "halo5.tex");
    haloTexture7 = (_texture *)lumpFindResource("fx.lmp", "halo7.tex");
    haloTexture8 = (_texture *)lumpFindResource("fx.lmp", "halo8.tex");
#ifdef FAYDARK_PC
    if (host_title)
        host_title();               // the start screen, with a level behind it; afterwards everything is as it is here
    if (!host_slot || !host_slot(0, 0)) {           // no logos when a saved game was chosen there
#endif
    engineDisplayDisable = 4;
    engineSetScreenColor(-0x80, -0x80, -0x80, 0);
    simpleDrawLoop(displaySOELogo);
    engineDisplayDisable = 4;
    if (!skipIntro) {
        engineSetScreenColor(-0x80, -0x80, -0x80, 0);
        simpleDrawLoop(displaySBLogoScreen);
    }
#ifdef FAYDARK_PC
    }
#endif
    MC_Configure();
    simpleDrawLoop(mcProcess);
    engineDisplayDisable = 5;
    if (pad[0].buttons == 0x400E)
        worldWaterBumpSpeed = 1;
    if (findArg(argc, argv, "--net", false))
        netNetworkMode = 1;
    scePrintf("preMainLoop %dk %dk\n", (unsigned)sceSifQueryMaxFreeMemSize() >> 10, (unsigned)sceSifQueryTotalFreeMemSize() >> 10);
    _engineCheckStack("core.cc", 0xB86);
    initChars(argc, argv);
    for (;;) {
        gameInit();
        lumpClear(5);
#ifdef FAYDARK_PC
        if (host_slot && host_slot(0, 0)) {         // gameLoop() gets it
            gameLoop();
            continue;
        }
        if (host_level && !netNetworkMode) {        // straight into a level (port/app, --level)
            nmPlayers = gamePlayersPresent = host_players;
            for (int p = 0; p < nmPlayers; p++)
                playerInit(p, (host_race + p * 3) % 10, "Tester", 0, 0, 0, 0, 0);
            strcpy(levelName, host_level);
            levelName[0x50] = -1;
            gameLoop();
            continue;
        }
#endif
        if (findArg(argc, argv, "--mainmenu", false))
            frontEndInit(0);
        if (!netNetworkMode) {
            frontEndInit(0);
            if (fromSRSButEnteringGame)
                fromSRSButEnteringGame = 0;
            else if (fromSRS) {
                frontEndStartInNetMenu();
                fromSRS = 0;
            }
        }
        gameLoop();
        if (netInitState)
            netFree(false);
        if (coreLaunchSRS)
            launchSRS();
    }
}
