// Unit main/debugRecall: the debug and pause menu helpers.
#include "pad.h"
#include "net.h"
#include "gameobject.h"
#include "trigger.h"
#include "objectlists.h"
#include "debugrecall.h"
#include "netlobby.h"
#include "texture.h"        // _worldHeader
#include "font.h"
#include "player.h"

extern "C" char *strcpy(char *, const char *);
extern char levelName[];
extern int gamePause;
extern int gameControlPaused;
extern char particlesPaused;
extern char startMenuState_004841C8;
extern char debugPauseMenuOn;
extern char exitToMenuMode;
int soundGetStreamPlayStatus(int stream);
void soundFadeStream(int stream);
void msgHudSetPlayerBusy(char player, char busy);
int netGetLocalPlayerNm(int i);
void pauseMenuFrameRun(void);
void engineRemoveTask(void (*task)(void));
extern int GLISTSIZE;
extern unsigned long long *glistp;
extern unsigned long long *gstart;
extern "C" int strcmp(const char *, const char *);
extern int jumping;

extern struct pad netLocalPad[];
extern struct pad pad[4];
extern int gameBailFromGameLoop;
extern char useRaceMenu;
extern char waitNetExitCount;
extern char cutMode;
extern char MC_Debug;
extern int frontendControllerConfigRunning;
extern int lastWarpPos;
extern int padAcceptButtonFontChar;
extern int padBackButtonFontChar;
extern int padAcceptButton;
extern int padBackButton;
extern int drawFrameNm;
extern char kickMenuList[5];            // the number of the player on each line of the kick menu
extern float soundSfxVolume;
extern float soundMusicVolume;
extern unsigned short hudFooterUni[];
extern Font *defaultFont;
extern Font *mediumFont;
extern Menu optionMenu[] asm("optionMenu_0037EFF0");
extern Menu commMenu[] asm("commMenu_0037F0E0");
extern Menu preConfigure[] asm("preConfigure_0037F150");
extern Menu kickMenu[];
extern Menu warpMenu[];
extern "C" char *strcat(char *, const char *);
extern "C" char *strchr(const char *, int);
unsigned short *textGetString(char *name);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void soundStartGlobalMusic(char *name, int volume);
void soundUpdateMusicVolume();
void soundUpdateAdjustments();
int netPlayerIsConnected(int i);
void showCoords();
void frontendRunControllerConfig();
int MC_GetAsyncMode();
void msgHudPlayerExit();
void netRestoreButtonConfigs();
void debugClearStartMenu();
void hudShowMsg(unsigned short *title, unsigned short *body, unsigned short *foot, int a, int b, int c);
int hudRunYesNo(unsigned short *text, int a, int b, int c, int d);
int gameMaybeSaveConfig(int player, int ask);
void gamePopConfig();
void gamePushConfig();
int DLG_Active();
int engineTaskActive(char *name);
void MC_SaveGameBrowser(int player);
void MC_LoadGameBrowser(int player, int a);
void coreInterfaceFlare(int a);
void msgHudRecall(char player);
void shopStart(int a, int b, int c);
void MC_ChangePlayers(int player, unsigned short *text, int a, int b, int c);
void hudNetLevelWarp(char *name);
void frontendInitControllerConfig(int player);
void netKickPlayer(int player);
void cleanUp();
void menuDraw(int x, int y, Menu *menu, unsigned color, unsigned selColor, Font *font, _texture *tex, int player);
int menuRun(Menu *menu, struct pad *p, int *changed);
void menuSetPos(Menu *menu, int line);
void textureDrawColor(_texture *tex, int x, int y, int color, unsigned rgba);
void fontStart(Font *font, int a, unsigned color, int b);
void fontPrintCenteredu(int x, int y, unsigned short *text, int most);
void fontEnd();

void removeItemFromInventory(int player, int index, int page, int a);
void playerRecomputeWeight(int player);

extern int nmPlayersAlive;
extern int playersAlive[4];
int gameCheckNoSaveZone(void);
struct AnimationHeader;
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
void *lumpFindResource(char *lump, char *name);
void killExpendableFunc(GameObject *o);
void debugClearStartMenu(void);
// Whether `level` is one of the hub levels.
static inline int atHubLevel(char *level)
{
    if (strcmp("kelethin", level) == 0)
        return 1;
    if (strcmp("gnomehub", level) == 0)
        return 1;
    if (strcmp("beachhub", level) == 0)
        return 1;
    if (strcmp("elfhub", level) == 0 || strcmp("elfhubn", level) == 0)
        return 1;
    return strcmp("airhub", level) == 0;
}

// The recall spell of player `who`: refused in a no-save zone, when dead, or at a hub level when
// the player has no recall target; away from a hub it uses up a recall potion of the third inventory page (and is refused
// without one). Then every living player is wrapped in a recall effect and the game resumes.
void debugRecall(int who)
{
    debugClearStartMenu();
    if (gameCheckNoSaveZone()) {
        hudSetInfoMessage(textGetString("ErrorCannotRecall"), 180, -1, 0);
        return;
    }
    if (player[who].hp <= 0.0f) {
        hudSetInfoMessage(textGetString("ErrorCannotRecallDead"), 180, -1, 0);
        return;
    }
    char *level = levelName + 0x51;
    int atHub = atHubLevel(level);
    if (atHub && strcmp((char *)&player[0] + 0x24, "None") == 0) {
        hudSetInfoMessage(textGetString("ErrorNoRecallTarget"), 180, -1, 0);
        return;
    }
    int found = 0;
    if (!atHub) {
        PlayerGold *p = &player[who];
        if (p->creature && p->hp > 0.0f) {
            for (int i = 0; i < p->pages[2].used; i++) {
                if (strcmp(p->pages[2].slots[i].entry->name, "recallpotion") == 0) {
                    found = 1;
                    if (--p->pages[2].slots[i].quantity == 0)
                        removeItemFromInventory(who, i, 2, 0);
                    break;
                }
            }
        }
    }
    if (atHub || found) {
        recallOn = 60;
        for (int i = 0; i < nmPlayersAlive; i++)
            new (blockAlloc(sizeof(RecallEffect))) RecallEffect(player[playersAlive[i]].creature->pos);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_gatescroll.anm"), 0, 1.0f);
        if (soundGetStreamPlayStatus(0) & 0x40)
            soundFadeStream(0);
        gamePause = 0;
        gameControlPaused = 0x3C;
        particlesPaused = 0;
    } else {
        hudSetInfoMessage(textGetString("ErrorNoRecallCharges"), 180, who, 0);
    }
}

// Level cleanup pass 1: everything but push triggers, save points and NPCs that is deletable is poked (it wants to
// vanish) and the grid is swept for objects flagged to be killed.
void cleanUpFunc1(GameObject *o)
{
    if (typeid(*o) == typeid(PushTrigger))
        return;
    if (typeid(*o) == typeid(Savepoint))
        return;
    if (typeid(*o) == typeid(NPC))
        return;
    if (o->flags & 0x100000) {
        o->msg_poke(0);
        objectIterateGrid(killExpendableFunc);
    }
}

// Level cleanup pass 2: everything that is not a player is hurt by the player for 300 (gold is picked up instead,
// containers and charmable objects run one more step first), then the grid is swept for what died.
void cleanUpFunc2(GameObject *o)
{
    if (o->flags & 0x40)
        return;
    if (typeid(*o) == typeid(Gold)) {
        o->msg_collision(player[0].creature);
        return;
    }
    o->msg_hurt(300.0f, player[0].creature, 0x40);
    if (o->flags & 0x20)
        o->msg_run();
    if (typeid(*o) == typeid(Container))
        o->msg_run();
    objectIterateGrid(killExpendableFunc);
}

// Level cleanup: everything that is not a player is hurt and swept away, then of the items in the first player's three
// pages only the most valuable of each class is kept; the others are sold off (their worth added to the gold).
void cleanUp(void)
{
    int gold = 0;
    objectIterateGrid(cleanUpFunc2);
    objectIterateGrid(cleanUpFunc1);
    for (int page = 0; page < 3; page++) {
        int best[16];
        for (int i = 15; i >= 0; i--)
            best[i] = 0;
        for (int i = 0; i < player[0].pages[page].used; i++) {
            item::description d = *(item::description *)&player[0].pages[page].slots[i];
            int c = 0;                  // the class: weapons are bows (1) or other (0), armor and the third page's items go by their slot
            switch (page) {
            case 0:
                c = 0;
                if (d.entry->weaponKind == 4)
                    c = 1;
                break;
            case 1:
                c = d.entry->armorKind;
                break;
            case 2:
                c = d.entry->armorKind == 0xF ? -1 : d.entry->armorKind;
                break;
            }
            if (c >= 0) {
                int v = item::getValue(&d);
                if (best[c] < v)
                    best[c] = v;
            }
        }
        for (int i = 0; i < player[0].pages[page].used; i++) {
            item::description d = *(item::description *)&player[0].pages[page].slots[i];
            int c = 0;
            switch (page) {
            case 0:
                c = 0;
                if (d.entry->weaponKind == 4)
                    c = 1;
                break;
            case 1:
                c = d.entry->armorKind;
                break;
            case 2:
                c = d.entry->armorKind == 0xF ? -1 : d.entry->armorKind;
                break;
            }
            if (c >= 0) {
                int v = item::getValue(&d);
                if (v < best[c]) {
                    gold += (int)((float)v * 0.4f);     // a sale brings 40% of the value
                    removeItemFromInventory(0, i, page, 0);
                    i--;
                } else {
                    best[c]++;
                }
            }
        }
    }
    playerRecomputeWeight(0);
    player[0].gold += gold;
}

// Whether the game camera is following the players.
static inline bool cameraFollows() { return gameCam->mode == 1; }
// The names of the menu lines, which the menu tables have too.
static inline void fadeMusic()
{
    if (soundGetStreamPlayStatus(0) & 0x40)
        soundFadeStream(0);
}
// Closes the menu; the players' controls come back after a second.
static inline void closeMenu()
{
    debugClearStartMenu();
    gameControlPaused = 60;
    fadeMusic();
}
// The rest of newLevel, as the menu expands it.
static inline void startLevel()
{
    levelName[0x50] = -1;
    debugClearStartMenu();
    gamePause = 0;
    gameControlPaused = 60;
    particlesPaused = 0;
    startMenuState_004841C8 = 0;
    fadeMusic();
}
static inline int connectedPlayers()
{
    int n = 1;
    for (int i = 0; i < 4; i++) {
        if (i + 1 < nmPlayers && netPlayerIsConnected(i + 1))
            n++;
    }
    return n;
}

// One of two names.
static inline char *pickText(bool c, char *a, char *b) { return c ? a : b; }
// A frame of the pause menu: the lines that depend on the network game, the questions that are open (leaving a network game, leaving to the main menu,
// keeping the changed settings; menuNm 51), the drawing, and what the accept and the back button do in the menu shown (menuNm 0 the pause menu, 1 the
// level list, 2 options, 3 the controls, 4 the players to throw out, 5 communication).
// Names, because retail has these five texts elsewhere: written out here, tools/eecc.py keeps them in one piece with the texts around them.
extern const char D_004638E0[], D_00463968[], D_00463990[], D_00463918[], D_004639A0[];     // "menu_returntogame", "menu_levelwarp", "Clean Up", "menu_option", "menu_restartrace"
void pauseMenuFrameRun()
{
    int n = 0;
    while (mainMenu[n].name)
        n++;
    for (int i = 0; mainMenu[i].name; i++) {
        if (!strcmp(mainMenu[i].name, "menu_exittomenu") || !strcmp(mainMenu[i].name, "menu_exitmultiplayer"))
            mainMenu[i].name = pickText(netNetworkMode, (char *)"menu_exitmultiplayer", "menu_exittomenu");
        if (!strcmp(mainMenu[i].name, "menu_kickplayers")) {
            if (netNetworkMode && netGetLocalPlayerNm(0) == 0) {
                if (connectedPlayers() > 1)
                    mainMenu[i].flags &= ~1;
                else
                    mainMenu[i].flags |= 1;
            } else
                mainMenu[i].flags |= 1;
        }
    }
    if (MC_Debug && menu_004842D4 != warpMenu)
        showCoords();
    if (frontendControllerConfigRunning) {
        frontendRunControllerConfig();
        return;
    }
    if (MC_GetAsyncMode() != -1)
        return;
    if (waitNetExitCount) {
        if (--waitNetExitCount == 0) {
            msgHudPlayerExit();
            netRestoreButtonConfigs();
            debugClearStartMenu();
            netNetworkMode = 0;
            gameBailFromGameLoop = 1;
        } else
            hudShowMsg(textGetString("netDisconnectTitle"), textGetString("netDisconnectBody"), 0, 128, 0, 0);
        return;
    }
    if (exitToMenuMode) {
        int r = hudRunYesNo(netNetworkMode ? textGetString("exitMultiplayerMsg") : textGetString("exitToMenuMsg"), 0, -1, 0, 0);
        if (r == 1)
            exitToMenuMode = 0;
        if (r == 2) {
            if (netNetworkMode)
                waitNetExitCount = 120;
            else
                waitNetExitCount = 1;
            msgHudPlayerExit();
            exitToMenuMode = 0;
        }
        return;
    }
    if (menuNm_004842D0 == 51) {
        int answer = 1;
        if (gameMaybeSaveConfig(0, 1)) {
            answer = 2;
            usprintf(hudFooterUni, textGetString("MemcardYesNo"), padAcceptButtonFontChar, padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            hudShowMsg(textGetString("maybeSaveConfigTitle"), textGetString("maybeSaveConfigBody"), hudFooterUni, 128, 0, 0);
            if (!(netLocalPad[netGetLocalPlayerNm(0)].pressed & padAcceptButton))
                answer = (netLocalPad[netGetLocalPlayerNm(0)].pressed & padBackButton) != 0;
        }
        if (answer) {
            menuNm_004842D0 = 0;
            menu_004842D4 = mainMenu;
            if (answer == 2)
                gameMaybeSaveConfig(0, 0);
            else
                gamePopConfig();
        }
        return;
    }
    for (int i = 0; menu_004842D4[i].name; i++) {
        if (!strcmp(menu_004842D4[i].name, "menu_loadgame") || !strcmp(menu_004842D4[i].name, "menu_controls")) {
            if (netNetworkMode)
                menu_004842D4[i].color = 5;
            else
                menu_004842D4[i].color = 0;
        } else if (!strcmp(menu_004842D4[i].name, "menu_recall")) {
            if (player[netGetLocalPlayerNm(0)].hp <= 0.0f || DLG_Active() || engineTaskActive("jumpgate") || !cameraFollows() ||
                (player[netGetLocalPlayerNm(0)].creature && ((Player *)player[netGetLocalPlayerNm(0)].creature)->vehicle))
                menu_004842D4[i].color = 5;
            else
                menu_004842D4[i].color = 0;
        } else if (!strcmp(menu_004842D4[i].name, "menu_changeplayers")) {
            if (!(gameCheckNoSaveZone() || netNetworkMode || DLG_Active() || !cameraFollows()))
                menu_004842D4[i].color = 0;
            else
                menu_004842D4[i].color = 5;
            break;
        }
    }
    menuDraw(320, 240, menu_004842D4, 0x4E646868, 0x7D4C6A73, defaultFont, (_texture *)lumpFindResource("hud.lmp", "menulong.tex"), menuPlayerNm);
    fontStart(mediumFont, 7, 0x80464646, -1);
    unsigned short help[256];
    usprintf(help, textGetString("AcceptExit"), padAcceptButtonFontChar, padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    fontPrintCenteredu(320, 412, help, 1000000);
    fontEnd();
    textureDrawColor((_texture *)lumpFindResource("hud.lmp", "helpbar.tex"), 0, 412, 7, 0x40808080);
    if (menu_004842D4 == preConfigure) {
        for (int i = 0; i < nmPlayers; i++)
            strcpy(menu_004842D4[i].name, (char *)&player[i]);
        menu_004842D4[nmPlayers].name = 0;
    }
    float sfx = soundSfxVolume;
    float music = soundMusicVolume;
    int line = menuRun(menu_004842D4, &netLocalPad[menuPlayerNm], 0);
    if (soundSfxVolume != sfx && !(drawFrameNm & 7))
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_tab.anm"), 0, 1.0f);
    static int endTimer;
    if (soundMusicVolume != music) {
        if (!(soundGetStreamPlayStatus(0) & 0x20))
            soundStartGlobalMusic("mx_main_l.vag", 65);
        endTimer = 0;
    }
    endTimer++;
    if (endTimer > 240 && (soundGetStreamPlayStatus(0) & 0x40))
        soundFadeStream(0);
    soundUpdateMusicVolume();
    soundUpdateAdjustments();
    if (netLocalPad[menuPlayerNm].pressed & padAcceptButton) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
        Menu *menu = menu_004842D4;
        switch (menuNm_004842D0) {
        case 0:
            if (!strcmp(menu[line].name, D_004638E0))
                closeMenu();
            else if (!strcmp(menu_004842D4[line].name, "menu_savegame"))
                MC_SaveGameBrowser(menuPlayerNm);
            else if (!strcmp(menu_004842D4[line].name, "menu_loadgame")) {
                closeMenu();
                MC_LoadGameBrowser(menuPlayerNm, 1);
            } else if (!strcmp(menu_004842D4[line].name, D_00463968)) {
                menu_004842D4 = warpMenu;
                menuNm_004842D0 = 1;
                coreInterfaceFlare(0);
                colorLevelNames(menu_004842D4);
                int i;
                for (i = 0; menu_004842D4[i].name; i++) {
                    if (!strcmp(menu_004842D4[i].name, levelName + 0x51))
                        break;
                }
                menuSetPos(menu_004842D4, menu_004842D4[i].name ? i : lastWarpPos);
            } else if (!strcmp(menu_004842D4[line].name, "menu_kickplayers")) {
                for (int i = 0; i < 4; i++)
                    kickMenu[i + 1].name = 0;
                int n = 1;
                for (int i = 0; i < 4; i++) {
                    if (i + 1 < nmPlayers && netPlayerIsConnected(i + 1)) {
                        kickMenuList[n] = i + 1;
                        kickMenu[n].name = player[i + 1].name;
                        n++;
                    }
                }
                menuSetPos(kickMenu, 1);
                menu_004842D4 = kickMenu;
                menuNm_004842D0 = 4;
                coreInterfaceFlare(0);
            } else if (!strcmp(menu_004842D4[line].name, "menu_recall"))
                msgHudRecall(menuPlayerNm);
            else if (!strcmp(menu_004842D4[line].name, "Enter Shop")) {
                shopStart(0, 0, 1);
                debugClearStartMenu();
            } else if (!strcmp(menu_004842D4[line].name, D_00463990))
                cleanUp();
            else if (!strcmp(menu_004842D4[line].name, "menu_exittomenu") || !strcmp(menu_004842D4[line].name, "menu_exitmultiplayer")) {
                coreInterfaceFlare(0);
                exitToMenuMode = 1;
            } else if (!strcmp(menu_004842D4[line].name, "menu_changeplayers"))
                MC_ChangePlayers(menuPlayerNm, textGetString("MemcardPlayerChangerPost"), 4, 1, 0);
            else if (!strcmp(menu_004842D4[line].name, D_00463918)) {
                menuNm_004842D0 = 2;
                menu_004842D4 = optionMenu;
                gamePushConfig();
            } else if (!strcmp(menu_004842D4[line].name, D_004639A0))
                {
                strcpy(levelName, "lava3");
                startLevel();
            } else if (!strcmp(menu_004842D4[line].name, "menu_quitrace"))
                {
                strcpy(levelName, "lava2");
                startLevel();
            } else if (!strcmp(menu_004842D4[line].name, "menu_moremenu")) {
                coreInterfaceFlare(0);
                menu_004842D4 = mainMenu;
            }
            break;
        case 1: {
            char name[200];
            strcpy(name, menu[line].name);
            if (strchr(name, '_'))
                *strchr(name, '_') = 0;
            strcat(name, ".tex");
            if (!cutMode) {
                lastWarpPos = line;
                if (netNetworkMode)
                    hudNetLevelWarp(menu_004842D4[line].name);
                else {
                    strcpy(levelName, menu_004842D4[line].name);
                    startLevel();
                }
            }
            break;
        }
        case 2:
            if (!strcmp(menu[line].name, "menu_controls")) {
                menuNm_004842D0 = 3;
                menu_004842D4 = preConfigure;
            } else if (!strcmp(menu_004842D4[line].name, "menu_comm")) {
                menuNm_004842D0 = 5;
                menu_004842D4 = commMenu;
            }
            break;
        case 3:
            frontendInitControllerConfig(line);
            break;
        case 4:
            netKickPlayer(kickMenuList[line]);
            debugClearStartMenu();
            break;
        }
        if (menu_004842D4 != menu && menu_004842D4 != warpMenu && menu_004842D4 != kickMenu)
            menuSetPos(menu_004842D4, 0);
    }
    if (netLocalPad[menuPlayerNm].pressed & padBackButton) {
        if (menuNm_004842D0 == 0) {
            if (menu_004842D4 == mainMenu && useRaceMenu) {
                menu_004842D4 = raceMainMenu;
                coreInterfaceFlare(0);
            } else
                closeMenu();
            return;
        }
        if (menuNm_004842D0 == 3 || menuNm_004842D0 == 5) {
            menuNm_004842D0 = 2;
            menu_004842D4 = optionMenu;
        } else if (menuNm_004842D0 == 2)
            menuNm_004842D0 = 51;
        else {
            menuNm_004842D0 = 0;
            menu_004842D4 = mainMenu;
        }
        coreInterfaceFlare(0);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_back.anm"), 0, 1.0f);
    }
}

// Opens the pause menu of a player who presses start (and closes it again when it is the main menu), unless the game is
// in a state that does not allow it (paused, cutscene, loading, jump gate, dialog...).
void debugCheckForPauseMenuStart(void)
{
    if (GLISTSIZE - (glistp - gstart) >= 3000) {
        if (coreLoading || recallOn)
            return;
        if ((!gameIsPaused() && !cutMode && !jumpGateJumping() && !hudNetWaiting &&
             (netNetworkMode || (cameraFollows() && !DLG_Active())) &&
             !(player[netGetLocalPlayerNm(0)].creature && (player[netGetLocalPlayerNm(0)].creature->flags & 0x400000))) ||
            startMenuState_004841C8) {
            char toggled;
            for (int i = 0; i < nmPlayers; i++) {
                if (!netPlayerIsLocal(i))
                    continue;
                if (!(pad[i].pressed & 0x800))
                    continue;
                if (!netNetworkMode && player[i].hp <= 0.0f)
                    continue;
                if (MC_Busy())
                    continue;
                if (startMenuState_004841C8 && menu_004842D4 != mainMenu)
                    continue;
                menuPlayerNm = i;
                toggled = !startMenuState_004841C8;
                if (!startMenuState_004841C8) {
                    startMenuState_004841C8 = toggled;
                    msgHudSetPlayerBusy(menuPlayerNm, 1);
                    if (!netNetworkMode) {
                        gamePause = 1;
                        particlesPaused = 1;
                    }
                    menu_004842D4 = mainMenu;
                    if (MC_Debug && pad[0].buttons == 0x803)
                        menu_004842D4 = superMainMenu;
                    if (strcmp(levelName + 0x51, "lava3") == 0)
                        useRaceMenu = 1;
                    else
                        useRaceMenu = 0;
                    if (useRaceMenu)
                        menu_004842D4 = raceMainMenu;
                    menuSetPos(menu_004842D4, 0);
                    menuNm_004842D0 = 0;
                    coreInterfaceFlare(0);
                    debugPauseMenuOn = 1;
                    waitNetExitCount = 0;
                    engineAddTask(pauseMenuFrameRun, 0x34, "pauseMenu", 1);
                    return;
                } else if (menu_004842D4 == mainMenu) {
                    if (debugPauseMenuOn) {
                        startMenuState_004841C8 = 0;
                        exitToMenuMode = 0;
                        if (!netNetworkMode) {
                            gamePause = 0;
                            particlesPaused = 0;
                        }
                        debugPauseMenuOn = 0;
                        msgHudSetPlayerBusy(netGetLocalPlayerNm(0), 0);
                        engineRemoveTask(pauseMenuFrameRun);
                    } else {
                        startMenuState_004841C8 = toggled;
                    }
                    if (soundGetStreamPlayStatus(0) & 0x40)
                        soundFadeStream(0);
                    gameMaybeSaveConfig(0, 0);
                    return;
                } else {
                    goto store;
                }
            }
            return;
store:
            startMenuState_004841C8 = toggled;
        }
    }
}

// An object with flag 0x1000 set and 0x100000 clear is removed.
void killExpendableFunc(GameObject *o)
{
    if ((o->flags & 0x101000) == 0x1000)
        delete o;
}

// Starts the level `name` from the debug menu.
void newLevel(char *name)
{
    strcpy(levelName, name);
    levelName[0x50] = -1;
    debugClearStartMenu();
    gamePause = 0;
    gameControlPaused = 0x3C;
    particlesPaused = 0;
    startMenuState_004841C8 = 0;
    if (soundGetStreamPlayStatus(0) & 0x40)
        soundFadeStream(0);
}

// Closes the debug pause menu, giving the game back to the player.
void debugClearStartMenu(void)
{
    if (debugPauseMenuOn) {
        startMenuState_004841C8 = 0;
        exitToMenuMode = 0;
        if (!netNetworkMode) {
            gamePause = 0;
            particlesPaused = 0;
        }
        debugPauseMenuOn = 0;
        msgHudSetPlayerBusy(netGetLocalPlayerNm(0), 0);
        engineRemoveTask(pauseMenuFrameRun);
    }
}


void debugClearStartMenu(void);

// Colours the lines of a level list: the level being played (7 when a line is no level, 6 for the other levels, 0 for the
// current one). Indexed (`menu[i]`) so the name is read again for the call, as retail does; the colour is stored as 0 and
// then 6.
void colorLevelNames(Menu *menu)
{
    int current = MC_NameToAct(levelName + 0x51);
    for (int i = 0; menu[i].name; i++) {
        int act = MC_NameToAct(menu[i].name);
        if (act == -1) {
            menu[i].color = 7;
        } else {
            menu[i].color = 0;
            if (act != current)
                menu[i].color = 6;
        }
    }
}
