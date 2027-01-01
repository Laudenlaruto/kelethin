// gameLoop (unit main/startNewWorld), on its own.
#include "player.h"
#include "net.h"
#include "resource.h"
#include "texture.h"

struct GamestateInit {
    char *name;                 // 0x00: the state the scripts start in, 0 = none
    int value;                  // 0x04
};

extern "C" {
int strcmp(const char *a, const char *b);
void scePrintf(const char *fmt, ...);
unsigned int sceSifQueryMaxFreeMemSize();
unsigned int sceSifQueryTotalFreeMemSize();
int ReferThreadStatus(int id, void *info);
}

void gameInit();
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void worldRunWaterTask();
void gameSetObjectVis();
void plotRouteTask();
void gameMiscTaskSync();
void textMessageProcess();
void textMessageDraw();
void commProcess();
void inventoryInit();
void engineSetDisplayDisable(int mode);
void lightVU0StoppedProcessing();
void scriptSetGameState(char *name, int value);
int DLG_Active();
void playerPlaySound(int who, int sound);
int engineTaskActive(char *name);
int MC_Busy();
int mcProcessKick();
void subDrawLoop(int (*callback)());
void simpleDrawLoop(int (*callback)());
void netWaitForPeersToCatchUp();
void netInit();
void netStartNetworkGameInit();
int netStartNetworkGameFrame();
void netStart();
int MC_GetAsyncMode();
void _engineCheckStack(const char *file, int line);
void startNewWorld();
void enginePushBorderColor(unsigned int color);
void enginePopBorderColor();
void scriptRun();
void netStartLevel();
void enumerateAlivePlayers();
void gameDrawWorld();
void cutRunFrame(bool draw);
void cdProcess();
void texProcessLoad(int n);
void texProcessDecompress();
int texIsLoading();
int texIsDecompressing();
void netGameStep(bool a, bool b);
void netClearContact();
int netInContact();
void shopStart(int player, int a, int kind);
void P_Clear();
void drawListClear();
void engineSetScreenColor(int r, int g, int b, int a);
void *lumpQuery(char *name);
LumpEntry *lumpFindByType(void *lump, char *type, int n);
void textureInitTexture(_texture *t);
void engineLoadEnvTex(_texture *t);
void engineFrameStart(unsigned int clearColor, bool wait);
void lumpCheck();
int engineGetAIStepCount();
void padProcess();
void coreGameStep(int n, int unused);
void engineRunTasks(int a, int b);
void engineSetBlur(int v);
void engineSetVideoMode(bool full);
void runMusic();
void soundFrame();
void animFrame();
namespace item {
void picProcess();
}
void engineFrameEnd(bool wait);
void scriptSetScript(void *script);
void gameClear(int mode);
void soundResetStream(int stream);
void lumpClear(int level);
void playerDeallocateArmorCaches();
void debugClearStartMenu();
void frontEndInit(int mode);

extern int frameNm;
extern int drawFrameNm;
extern unsigned int eRandState;
extern unsigned int syncRandState;
extern char netNetworkMode;
extern char levelName[];
extern char supersampleMode;
extern int gameBailFromGameLoop;
extern float coreInterfaceBrightness[4];
extern float coreInterfaceFadeUpVal[4];
extern GamestateInit superGamestateInit;
extern int coreLevelCommentTimer;
extern char cutMode;
extern int gamePause;
extern char interfaceOn;
extern int gamePlayersPresent;
extern int coreHeadsetResetTimer;
extern int commEnable;
extern char MC_KickProtect;
extern char netBroadCastStart;
extern char playerRecalled;
extern char recallEnter;
extern int musicTimer asm("musicTimer_004866C4");   // static in the unit
extern int netIsUp asm("initialized.1161");         // static in the function
extern int decompCount asm("decompCount.1162");     // static in the function
extern char MC_SavingOrLoading;
extern char MC_FrontEndImport;
extern char particlesPaused;
extern char worldDrawEnable;
extern char gameCreatureThinkSpinner;
extern int coreLoading;
extern int coreLoadingStart;
extern volatile unsigned char loadingScreenRequestExit;     // the loading thread waits for it
extern int loadThreadID;
extern char coreLoadingScreenRunning;
extern int coreSwitchScene;
extern int coreSwitchSceneStart;
extern unsigned int coreClearColor;
extern int engineLastAITime;
extern int engineFullFrameMode;
extern int netTrouble;
extern int engineDisplayDisable;
extern int bossMeterCurrent;
extern int bossMeterAlpha;
extern char cheatOn;


inline unsigned int randomNumber()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

// Complete and identical to retail with this inline assembly: outside a network game retail seeds its two random number
// generators from the cycle counter (two `mfc0 $9`), and that instruction has no C++ form.
inline unsigned int cycleCount()
{
    unsigned int count;
#ifdef FAYDARK_PC
    count = 0;                  // PC64: the cycle counter; it only seeds the random numbers
#else
    __asm__ volatile("mfc0 %0,$9" : "=r"(count));
#endif
    return count;
}

#define T0_COUNT (*(volatile int *)DEVICE(0x10000000))     // PC64: the EE's timer 0

inline void endLoadingScreen()
{
    int status;
    loadingScreenRequestExit = 1;
    do {
        status = ReferThreadStatus(loadThreadID, 0);
    } while (status != 0x10);
    coreLoadingScreenRunning = 0;
}

#ifdef FAYDARK_PC
extern void (*host_title)();        // port/platform/host.cpp
extern bool (*host_slot)(char *to, int size);
extern char ramSlot[0xB29C8];
extern int ranConfig, ranBrowser, syncState;
extern char MC_SavingOrLoading;
void MC_LoadGameBrowser(int pad, int fullLaunch);
void loadRamSlot(void);
#endif

// Runs the game until something asks to leave it: loads the level that levelName names, steps the game and draws, once a frame.
void gameLoop()
{
    frameNm = 0;
    if (netNetworkMode) {
        eRandState = 0;
    } else {
        eRandState = cycleCount();
        syncRandState = cycleCount();
    }
    levelName[0x51] = 0;
    levelName[0xF2] = 0;
    gameInit();
    engineAddTask(worldRunWaterTask, 0, "runwater", 2);
    inventoryInit();
    supersampleMode = 1;
    engineSetDisplayDisable(1);
    gameBailFromGameLoop = 0;
    lightVU0StoppedProcessing();
    coreInterfaceBrightness[0] = 1.0f;
    coreInterfaceBrightness[1] = 1.0f;
    engineAddTask(gameSetObjectVis, 0, "gameSetObjectVis", 0);
    engineAddTask(plotRouteTask, 1000, "plotroute", 0);
    engineAddTask(gameMiscTaskSync, 1, "gameMiscSync", 0);
    engineAddTask(textMessageProcess, 123, "textMessageProcess", 0);
    engineAddTask(textMessageDraw, 125, "textMessageDraw", 1);
    engineAddTask(commProcess, 124, "commProcess", 0);
    if (superGamestateInit.name) {
        scriptSetGameState(superGamestateInit.name, superGamestateInit.value);
        superGamestateInit.name = 0;
    }
#ifdef FAYDARK_PC
    // A saved game that was chosen on the start screen, as asyncLoadGame() leaves it: in its last step, which ends when the level is there. Not before gameInit(), which clears the slot
    if (host_slot && host_slot(ramSlot, sizeof ramSlot)) {
        MC_LoadGameBrowser(0, 1);
        ranConfig = ranBrowser = MC_SavingOrLoading = 1;
        syncState = 5;
        loadRamSlot();
    }
#endif

    while (!gameBailFromGameLoop) {
        if (coreLevelCommentTimer > 0 && !cutMode && !gamePause && !interfaceOn && !DLG_Active()) {
            if (--coreLevelCommentTimer == 1) {
                if (nmPlayers > 0)
                    playerPlaySound((int)randomNumber() % nmPlayers, 2);
            }
        }
        if (levelName[0] && gamePlayersPresent && !engineTaskActive("frontend") && nmPlayers > 0 && !MC_Busy()) {
            int alive = 0;
            for (int i = 0; i < nmPlayers; i++) {
                if (player[i].hp > 0.0f)
                    alive = 1;
            }
            if (!alive)
                levelName[0] = 0;
        }
        if (coreHeadsetResetTimer) {
            coreHeadsetResetTimer--;
            if (coreHeadsetResetTimer == 0)
                commEnable = 1;
        }

        if (levelName[0]) {
            if (netNetworkMode && MC_KickProtect)
                subDrawLoop(mcProcessKick);
            if (netNetworkMode)
                netWaitForPeersToCatchUp();
            frameNm = 0;
            scePrintf("to level %s\n", levelName);
            if (netNetworkMode && netBroadCastStart) {
                if (!netIsUp) {
                    netIsUp = 1;
                    netInit();
                    netStartNetworkGameInit();
                    simpleDrawLoop(netStartNetworkGameFrame);
                    netStart();
                }
            }
            if (!playerRecalled && !recallEnter)
                musicTimer = 60;
            engineSetDisplayDisable(1);
            if (!MC_SavingOrLoading && (MC_GetAsyncMode() != 7 || MC_FrontEndImport))
                gameCam->Reset(1, 0);
            particlesPaused = 0;
            worldDrawEnable = 0;
            gameCreatureThinkSpinner = 0;
            _engineCheckStack("core.cc", 0x666);
            startNewWorld();
            enginePushBorderColor(0xFF);
            _engineCheckStack("core.cc", 0x671);
            scePrintf("a\n");
            coreLoading = 10;
            coreLoadingStart = drawFrameNm;
            scePrintf("b\n");
            scriptRun();
            scePrintf("c\n");
            _engineCheckStack("core.cc", 0x6A4);
            if (netNetworkMode)
                netStartLevel();
            enginePushBorderColor(0xFFFF);
            while (coreLoading) {
                enumerateAlivePlayers();
                if (gameCam)
                    gameCam->Update();
                gameDrawWorld();
                if (cutMode)
                    cutRunFrame(true);
                cdProcess();
                texProcessLoad(-1);
                T0_COUNT = 0;
                texProcessDecompress();
                if (!texIsLoading())
                    coreLoading--;
                else
                    coreLoading = 10;
                for (int i = 0; i < nmPlayers; i++) {
                    if (player[i].creature && ((Player *)player[i].creature)->preCacheArmor()) {
                        if (coreLoading < 3)
                            coreLoading = 3;
                    }
                }
                if (drawFrameNm - coreLoadingStart > 300)
                    coreLoading = 0;
#ifdef FAYDARK_PC
                if (host_title && !nmPlayers)   // behind the start screen: what is still missing comes while it is covered
                    coreLoading = 0;
#endif
            }
            enginePopBorderColor();
            enginePopBorderColor();
            enginePushBorderColor(0xFF00);
            _engineCheckStack("core.cc", 0x6CD);
            scePrintf("d\n");
            if (netNetworkMode) {
                netGameStep(true, false);
                netClearContact();
                int last = drawFrameNm;
                while (!netInContact()) {
                    if (drawFrameNm != last) {
                        last = drawFrameNm;
                        netGameStep(true, true);
                    }
                    if (netTrouble > 600)
                        break;
                }
            }
#ifdef FAYDARK_PC
            if (host_title && !nmPlayers)
                ;                   // nobody buys anything there
            else
#endif
            if (strcmp("kelethin", levelName + 0x51) == 0)
                shopStart(0, 1, 1);
            else if (strcmp("gnomehub", levelName + 0x51) == 0)
                shopStart(0, 1, 2);
            else if (strcmp("beachhub", levelName + 0x51) == 0)
                shopStart(0, 1, 3);
            else if (strcmp("elfhub", levelName + 0x51) == 0 || strcmp("elfhubn", levelName + 0x51) == 0)
                shopStart(0, 1, 4);
            else if (strcmp("airhub", levelName + 0x51) == 0)
                shopStart(0, 1, 5);
            endLoadingScreen();
            P_Clear();
            drawListClear();
            engineSetDisplayDisable(6);
            engineSetScreenColor(-128, -128, -128, 0);
            worldDrawEnable = 1;
            if (lumpQuery("env.lmp")) {
                _texture *env = (_texture *)lumpFindByType(lumpQuery("env.lmp"), "etex", 0)->offset;
                textureInitTexture(env);
                engineLoadEnvTex(env);
            }
            frameNm = 0;
            _engineCheckStack("core.cc", 0x700);
            unsigned int most = sceSifQueryMaxFreeMemSize() >> 10;
            unsigned int total = sceSifQueryTotalFreeMemSize() >> 10;
            scePrintf("preLevelStart %dk %dk\n", most, total);
            enginePopBorderColor();
        }

        engineFrameStart((interfaceOn || coreLoading || coreSwitchScene) ? 0x80000000 : coreClearColor, false);
        lumpCheck();
        int start = T0_COUNT;
        int steps = engineGetAIStepCount();
        if (steps > 2)
            steps = 2;
        if (netNetworkMode) {
            netGameStep(false, false);
        } else {
            padProcess();
            coreGameStep(steps, 0);
        }
        engineLastAITime = T0_COUNT - start;
        engineRunTasks(0, 1);
        if (coreSwitchScene) {
            if (!texIsLoading()) {
                coreSwitchScene--;
                engineSetBlur(0x40);
            }
            if (drawFrameNm - coreSwitchSceneStart > 420) {
                coreSwitchScene = 0;
                engineSetBlur(0x40);
            }
            drawListClear();
        } else if (texIsDecompressing()) {
            if (decompCount++ > 20) {
                if (!engineFullFrameMode)
                    engineSetVideoMode(true);
            }
        } else {
            decompCount = 0;
        }
        runMusic();
        soundFrame();
        animFrame();
        cdProcess();
        texProcessLoad(-1);
        item::picProcess();
        texProcessDecompress();
        if (drawFrameNm % 600 == 0)
            scePrintf("still running %d min\n", drawFrameNm / 3600);
        if (coreLoading) {
            if (!texIsLoading())
                coreLoading--;
            else
                coreLoading = 10;
            if (drawFrameNm - coreLoadingStart > 420)
                coreLoading = 0;
            if (drawFrameNm > 2) {
                drawListClear();
                if (!coreLoading) {
                    engineSetScreenColor(-128, -128, -128, 0);
                    engineDisplayDisable = 0;
                }
            }
        }
        engineFrameEnd(false);
        for (int i = 0; i < 4; i++) {
            if (coreInterfaceBrightness[i] > 1.0f)
                coreInterfaceBrightness[i] = (coreInterfaceBrightness[i] - 1.0f) * 0.8f + 1.0f;
            if (coreInterfaceFadeUpVal[i] < 1.0f) {
                coreInterfaceFadeUpVal[i] += 0.12f;
                if (coreInterfaceFadeUpVal[i] > 1.0f)
                    coreInterfaceFadeUpVal[i] = 1.0f;
            }
        }
    }

    engineDisplayDisable = 2;
    bossMeterCurrent = 0;
    bossMeterAlpha = 0;
    engineSetDisplayDisable(1);
    cheatOn = 0;
    scriptSetScript(0);
    gameClear(1);
    soundResetStream(0);
    soundResetStream(1);
    soundResetStream(2);
    lumpClear(10);
    playerDeallocateArmorCaches();
    debugClearStartMenu();
    particlesPaused = 0;
    gamePause = 0;
    world = 0;
    if (gameBailFromGameLoop == 101)
        frontEndInit(1);
}
