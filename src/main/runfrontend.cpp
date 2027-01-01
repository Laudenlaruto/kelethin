// Unit main/runFrontEnd: the front end (title, menus, controller configuration, credits).
#include "net.h"
#include "pad.h"
#include "mcconfig.h"
#include "math3d.h"
#include "texture.h"
#include "debugrecall.h"

extern struct pad pad[4];
struct playerEntry;
PlayerGold *MC_GetTempPlayerStorage(int);
PlayerGold *MC_GetRamPlayerPtr(int);
extern int padAcceptButton, padBackButton;
extern int padAcceptButtonFontChar, padBackButtonFontChar;
extern Font *smallFont;
unsigned short *textGetString(char *id);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd(void);
void fontColor(unsigned int color, int a, int b);
void fontPrintu(int x, int y, unsigned short *text, int color);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
int fontStringSizeu(Font *font, unsigned short *text, int max);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void rectangleDraw(int x1, int y1, int x2, int y2, int z, unsigned int color);
void textureDrawBorder(int x, int y, int w, int h, int z, unsigned int color, char *lump, int a, int b);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
extern char netBroadCastStart;
extern char levelName[];
extern playerEntry playerSelectInfo[];
void MC_ByteCopy(void *, void *, int);
void netStartNetworkGameInit();

extern "C" void *memset(void *dst, int c, __SIZE_TYPE__ n);

extern char netAttemptLaunch;
extern int gameNoDraw;
extern int frontEndRunning;
extern char frontEndSuspend;
extern char hudNoDraw;
extern char attemptLoadGame;
extern char frontEndStartInCredits;
extern int isNetGame;
extern int menuNm_00484BA0;             // the current front-end menu: its entry count...
extern Menu *menu_00484BA4;             // ...and its entries
extern Menu frontMenu[];
extern Menu menuNetClientServer[];
extern Menu creditMenu[];
extern int creditsPosY;
extern int endTimer;
extern int endInit;
extern int lineShift;
extern int curFocus;
extern int frontendControllerConfigRunning;
extern int curSel;
extern int newSel;
extern float t_00484C80;                // how far the selection bar has moved from curSel to newSel, 0 to 1
extern int configMode;
extern int inGameConfigShuttingDown;
extern int askedForConfigLoad;
extern char configLumpLoaded;
extern int initializedLump;
extern void *myLumpBuffer;
extern int finishFrameCount;

class Camera;
extern Camera *gameCam;
void engineSetDisplayDisable(int v);
int engineSyncVBlank(void);
void engineRemoveTask(void (*task)(void));
void cutStop(void);
void soundFadeStream(int stream);
void soundStartGlobalMusic(char *name, int loop);
void texturePrepareToLockCacheBuffer(void);
void runFrontEnd(void);

extern char MC_LastModeSuccessful;
extern int autodemoTimer;
extern int musicPlaying;
extern float expWarnAlpha;               // how far the difficulty menu's note has faded in
extern int gamePause;
extern char floorDrawEnable;
extern char objectDrawEnable;
extern int engineHoldMpeg;
extern int emergencyMusicWaitAbort;
void MC_GetReadyForMainMenu(void);
void MC_LoadGameBrowser(int a, int b);
void padInitPadIndexMap(void);
void engineAddTask(void (*task)(void), int priority, char *name, int flags);
struct LumpHeader;
LumpHeader *lumpLoad(char *name);
extern char playerSelectNextName[0x40];
extern char playerSelectPrevName[0x40];
extern unsigned short *playerSelectExitMessage;
extern char playerSelectCount;
extern char playerSelectStartPlayer;
extern char playerSelectEnforce;
unsigned short *textGetString(char *name);
void scriptSetGameState(char *name, int value);
extern "C" char *strcpy(char *dst, const char *src);

extern "C" int sprintf(char *dst, const char *fmt, ...);
extern "C" char *strcpy(char *dst, const char *src);
extern "C" char *strcat(char *dst, const char *src);
extern "C" __SIZE_TYPE__ strlen(const char *s);
void MC_GetNetGameInfo(int *a, int *b, char *name);

extern char gameHidePlayers;
extern int musicStart;
extern int drawFrameNm;
extern char menuModeRebootQuestion;     // the front end asks whether to reboot (the console was on line before)
extern char coreClearNetLogFuck;
extern char coreLaunchSRS;
extern char coreBeenInSRS;
extern int gameBailFromGameLoop;
extern char startMenuState_00484BDC;
extern char *statusPtr;                 // set by the player select or the memory card screen the menu waits for
extern char playerSelectSuccessful;
extern unsigned short hudFooterUni[0x80];
extern Font *mediumFont;
extern float soundSfxVolume;
extern float soundMusicVolume;
extern Menu playerMenu[];
extern Menu gameTypeMenu[];
extern Menu difficultyMenu[];
extern Menu optionMenu_00428880[];
extern Menu commMenu_00428960[];
extern Menu preConfigure_004289D0[];
extern Menu menuNetImportOrNewPlayer[];
extern Menu menuNetImportOrNewGame[];
extern struct CreditsLine { char heading;               // 0x00
    char *text;                 // 0x04: 0 ends the list
} creditsText[];
void soundResetStream(int stream);
void soundClearStreamQue(int stream);
int soundGetStreamAmountPlayed(int stream);
int soundGetStreamPlayStatus(int stream);
void soundUpdateMusicVolume(void);
void soundUpdateAdjustments(void);
void hudRunNoControllers(int n);
int hudRunYesNo(unsigned short *text, int width, int who, int x, int y);
void hudShowMsg(unsigned short *title, unsigned short *body, unsigned short *footer, int alpha, int width, int fixedHeight);
void fontPrintCentered(int x, int y, char *text, int max);
float isin(int angle);
void menuDraw(int x, int y, Menu *menu, unsigned color, unsigned selColor, Font *font, _texture *tex, int sel);
int menuRun(Menu *menu, struct pad *p, int *changed);
void textureSmoothBorder(int x, int y, int w, int h, int z, unsigned int color, int a, int b, int c);
int paramRunning(void);
void netInit(void);
void netFree(bool full);
void netStart(void);
int netDoNewLaunch(void);
void engineReboot(void);
void gameDeathStart(int net);
void gameResetGameState(void);
void gamePushConfig(void);
void gamePopConfig(void);
void MC_ChangePlayers(int pad, unsigned short *title, int count, int launch, int import);
void playerInit(int p, int race, char *name, signed char look0, signed char look1, signed char look2, signed char look3, char *stats);
extern "C" int strcmp(const char *a, const char *b);

// The functions of this unit, in the original's order below.
void frontEndInit(int credits);
void launchPlayerSelect(void);
void stopCredits(void);
void frontEndCleanUp(int suspend);
void startNetLaunch(void);
void frontEndStartInNetMenu(void);
void frontendInitControllerConfig(int focus);
void frontendRunControllerConfig(void);
void setSRSInfo(void);

// Runs the front end for a frame: starts its music, draws and runs the current menu (or the controller configuration, the
// credits, a question), and does what the chosen line or the back button asks for.
void runFrontEnd(void)
{
    int changed = 0;
    gameHidePlayers = 1;
    if (!musicPlaying) {
        soundResetStream(0);
        if (frontEndStartInCredits) {
            soundStartGlobalMusic("mx_endcredits_ext_l.vag", 1);
        } else {
            soundStartGlobalMusic("mx_maintheme_l.vag", 2);
            soundStartGlobalMusic("mx_mainmenu_l.vag", 5);
        }
        musicPlaying = 1;
        musicStart = soundGetStreamAmountPlayed(0);
    }
    hudRunNoControllers(1);
    if (MC_Debug) {
        char build[0x100];
        sprintf(build, "Build: %s,  %s\n", "Dec 30 2003", "18:59:04");
        fontStart(smallFont, 4, 0x80808080, -1);
        fontPrintCentered(320, 30, build, 10000);
        fontEnd();
    }
    isin(drawFrameNm << 9);
    if (frontendControllerConfigRunning) {
        frontendRunControllerConfig();
        return;
    }
    if (menuNm_00484BA0 != 60 && menuNm_00484BA0 != 50 && !MC_Busy() && !netAttemptLaunch) {
        _texture *title = (_texture *)lumpFindResource("frontend.lmp", "title.tex");
        textureDrawColor(title, 320 - title->width / 2, 36, 5, 0x80808080);
    }
    if (MC_Busy())
        return;
    if (menuModeRebootQuestion) {
        int answer = hudRunYesNo(textGetString("rebootquestion"), 0, 0, 0, 120);
        if (answer == 2) {
            engineSetDisplayDisable(10);
            netInit();
            netFree(1);
            engineReboot();
        }
        if (answer == 1)
            menuModeRebootQuestion = 0;
        return;
    }
    if (netAttemptLaunch) {
        int state = netDoNewLaunch();
        if (state) {
            netAttemptLaunch = 0;
            if (state > 0) {
                coreClearNetLogFuck = 1;
                frontEndCleanUp(0);
                if (state == 1) {
                    gameDeathStart(1);
                } else {
                    netNetworkMode = 1;
                    gameResetGameState();
                    nmPlayers = netGameLaunchInfo.numPeers;
                    strcpy(levelName, "kelethin");
                    levelName[0x50] = -1;
                    gamePause = 0;
                }
                netStart();
            } else {
                menu_00484BA4 = menuNetClientServer;
                menuNm_00484BA0 = 2;
                netFree(0);
            }
        }
        return;
    }
    if (menuNm_00484BA0 == 55) {
        int save = 1;
        if (gameMaybeSaveConfig(0, 1)) {
            usprintf(hudFooterUni, textGetString("MemcardYesNo"), (float)padAcceptButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            hudShowMsg(textGetString("maybeSaveConfigTitle"), textGetString("maybeSaveConfigBody"), hudFooterUni, 128, 0, 0);
            if (pad[0].pressed & padAcceptButton)
                save = 2;
            else
                save = (pad[0].pressed & padBackButton) != 0;
        }
        if (save) {
            menuNm_00484BA0 = 0;
            menu_00484BA4 = frontMenu;
            if (save == 2)
                gameMaybeSaveConfig(0, 0);
            else
                gamePopConfig();
        }
        return;
    }
    if (menuNm_00484BA0 == 18 || menuNm_00484BA0 == 12) {
        startNetLaunch();
        return;
    }
    if (menuNm_00484BA0 == 17) {
        if (*statusPtr) {
            coreLaunchSRS = 1;
            frontEndCleanUp(1);
            gameBailFromGameLoop = 1;
            setSRSInfo();
            menuNm_00484BA0 = 18;
            return;
        }
        menuNm_00484BA0 = 15;
    }
    if (menuNm_00484BA0 == 11) {
        if (*statusPtr) {
            coreLaunchSRS = 1;
            frontEndCleanUp(1);
            gameBailFromGameLoop = 1;
            setSRSInfo();
            menuNm_00484BA0 = 12;
            return;
        }
        menuNm_00484BA0 = 10;
    }
    unsigned short text[0x50];
    if (!frontendControllerConfigRunning && !MC_Busy()) {
        fontStart((Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt"), 7, 0x64464646, -1);
        if (menuNm_00484BA0) {
            if (menuNm_00484BA0 == 60)
                usprintf(text, textGetString("Back"), (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            else
                usprintf(text, textGetString("AcceptBack"), (float)padAcceptButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        } else {
            usprintf(text, textGetString("Accept"), (float)padAcceptButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        if (!frontEndStartInCredits)
            fontPrintCenteredu(320, 412, text, 1000000);
        fontEnd();
    }
    Menu *players = menu_00484BA4;
    if (players == playerMenu) {
        int missing = 0;
        for (int i = 1; i < 4; i++) {
            if (!missing && pad[i].timeout) {
                players[i].color = 0;
            } else {
                players[i].color = 5;
                missing = 1;
            }
        }
    }
    if (menuNm_00484BA0 != 60) {
        Font *font = (Font *)lumpFindResource("frontend.lmp", "gamefontmed.fnt");
        _texture *back = (_texture *)lumpFindResource("frontend.lmp", "frontendmenu.tex");
        menuDraw(320, menu_00484BA4 == optionMenu_00428880 ? 238 : 331, menu_00484BA4, 0x6F1D392C, 0x80446B6A, font, back, 0);
    }
    float sfx = soundSfxVolume;
    float music = soundMusicVolume;
    int sel = 0;
    if (menuNm_00484BA0 != 60)
        sel = menuRun(menu_00484BA4, pad, &changed);
    static int musicTimer = 0;
    if (menu_00484BA4 == optionMenu_00428880) {
        if (soundSfxVolume != sfx) {
            if (!(drawFrameNm & 3))
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_tab.anm"), 0, 1.0f);
        }
        if (soundMusicVolume != music) {
            if (!(soundGetStreamPlayStatus(0) & 0x20))
                soundStartGlobalMusic("mx_mainmenu_l.vag", 65);
            musicTimer = 0;
        }
        soundUpdateMusicVolume();
        soundUpdateAdjustments();
    }
    musicTimer++;
    if (musicTimer > 120) {
        if (soundGetStreamPlayStatus(0) & 0x40)
            soundFadeStream(0);
    }
    if (menuNm_00484BA0 == 60) {
        fontStart(mediumFont, 7, 0x80000000, -1);
        for (int i = 0; creditsText[i].text; i++) {
            int y = creditsPosY + i * 19;
            int alpha;
            if (y > 300)
                alpha = 428 - y;
            else if (y < 128)
                alpha = y;
            else
                alpha = 128;
            if (alpha < 0)
                alpha = 0;
            else if (alpha > 128)
                alpha = 128;
            unsigned int color;
            if (creditsText[i].heading)
                color = ((unsigned int)(alpha * 0.715004f) << 24) | 0x1A444C;
            else
                color = ((unsigned int)(alpha * 0.737003f) << 24) | 0x405E5E;
            if (y >= -99 && y < 600) {
                if (!strcmp(creditsText[i].text, "END")) {
                    if (!endInit) {
                        endTimer = 1800;
                        endInit = 1;
                    }
                } else {
                    fontColor((alpha / 4) << 24, -1, 0);
                    fontPrintCentered(322, y + 2, creditsText[i].text, 10000);
                    fontColor(color, -1, 0);
                    fontPrintCentered(320, y, creditsText[i].text, 10000);
                }
            }
        }
        fontEnd();
        if (endTimer > 0) {
            if (frameNm % 3 == 0)
                creditsPosY--;
            if (endInit)
                endTimer--;
            if (pad[0].pressed & 0x20)
                stopCredits();
        } else {
            stopCredits();
            return;
        }
        if (frontEndStartInCredits) {
            rectangleDraw(0, 0, 640, 512, 6, 0x80000000);
            return;
        }
    }
    int who = 0;
    if (!paramRunning()) {
        for (int i = 0; i < 1; i++) {
            if (pad[i].pressed & padAcceptButton) {
                who = i + 1;
                break;
            }
        }
    }
    if (menu_00484BA4 == difficultyMenu) {
        unsigned short *line, *need = 0;
        if (sel == 0) {
            line = textGetString("difficulty1");
        } else if (sel == 1) {
            line = textGetString("difficulty2Level");
            if (!(MC_GameConfig.f00 & 1))
                need = textGetString("difficulty2");
        } else {
            line = textGetString("difficulty3Level");
            if (!(MC_GameConfig.f00 & 2))
                need = textGetString("difficulty3");
        }
        if (changed)
            expWarnAlpha = 0;
        expWarnAlpha += 0.06476644f;
        if (expWarnAlpha > 1.0f)
            expWarnAlpha = 1.0f;
        fontStart((Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt"), 6, ((unsigned int)(expWarnAlpha * 128.0f) << 24) | 0x2D5049, -1);
        fontPrintCenteredu(320, 363, line, 1000000);
        if (need)
            fontPrintCenteredu(320, 381, need, 1000000);
        fontEnd();
        int w = fontStringSizeu((Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt"), line, 1000000);
        int w2 = need ? fontStringSizeu((Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt"), need, 1000000) : 0;
        w = w > w2 ? w : w2;
        int width = w + 38;
        textureSmoothBorder(320 - width / 2, 362, width, need ? 54 : 34, 5, ((int)(expWarnAlpha * 55.0f) << 24) | 0x808080, 0, 0, 0);
    }
    if (menu_00484BA4 == preConfigure_004289D0) {
        for (int i = 1; i < 4; i++)
            menu_00484BA4[i].color = pad[i].timeout ? 0 : 5;
    }
    netNetworkMode = 0;
    if (who) {
        if (menuNm_00484BA0 != 60)
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
        Menu *old = menu_00484BA4;
        expWarnAlpha = 0;
        switch (menuNm_00484BA0) {
        case 0:
            if (!strcmp(menu_00484BA4[sel].name, "menu_startnewgame")) {
                menu_00484BA4 = gameTypeMenu;
                menuNm_00484BA0 = 1;
            } else if (!strcmp(menu_00484BA4[sel].name, "menu_loadsavedgame")) {
                MC_LoadGameBrowser(who - 1, 1);
                attemptLoadGame = 1;
            } else if (!strcmp(menu_00484BA4[sel].name, "menu_options")) {
                gamePushConfig();
                menu_00484BA4 = optionMenu_00428880;
                menuNm_00484BA0 = 50;
            } else if (!strcmp(menu_00484BA4[sel].name, "menu_credits")) {
                menu_00484BA4 = creditMenu;
                creditsPosY = 448;
                menuNm_00484BA0 = 60;
                lineShift = 0;
                soundClearStreamQue(0);
                soundStartGlobalMusic("mx_endcredits_ext_l.vag", 3);
            } else if (!strcmp(menu_00484BA4[sel].name, "Start Net Game")) {
                netNetworkMode = 1;
                netBroadCastStart = 1;
                curFocus = 0;
                engineSetDisplayDisable(10);
                engineSyncVBlank();
                frontEndCleanUp(0);
                gamePause = 0;
                gameDifficulty = 1;
                gameResetGameState();
                for (int i = 0; i < 4; i++)
                    playerInit(i, 1, "Toonces", 0, 0, 0, 0, 0);
                strcpy(levelName, "kelethin");
                levelName[0x50] = -1;
                return;
            }
            break;
        case 1:
            isNetGame = sel;
            if (sel) {
                menu_00484BA4 = menuNetClientServer;
                menuNm_00484BA0 = 2;
                memset(&netGameLaunchInfo, 0, sizeof(netGameLaunchInfo));
            } else {
                menu_00484BA4 = playerMenu;
                menuNm_00484BA0 = 20;
            }
            break;
        case 2:
            netGameLaunchInfo.flags &= ~1;
            if (sel == 0) {
                menu_00484BA4 = menuNetImportOrNewPlayer;
                menuNm_00484BA0 = 10;
            } else {
                netGameLaunchInfo.flags |= 1;
                menu_00484BA4 = menuNetImportOrNewGame;
                menuNm_00484BA0 = 15;
            }
            break;
        case 10:
            netGameLaunchInfo.flags &= ~6;
            if (sel == 0) {
                netGameLaunchInfo.flags |= 2;
                statusPtr = &playerSelectSuccessful;
                launchPlayerSelect();
            } else {
                netGameLaunchInfo.flags |= 4;
                statusPtr = &MC_LastModeSuccessful;
                MC_ChangePlayers(0, textGetString("net_playersetup"), 1, 0, 1);
            }
            menuNm_00484BA0 = 11;
            break;
        case 15:
            netGameLaunchInfo.flags &= ~6;
            if (sel == 0) {
                menuNm_00484BA0 = 16;
                menu_00484BA4 = difficultyMenu;
            } else {
                statusPtr = &MC_LastModeSuccessful;
                menuNm_00484BA0 = 17;
                MC_LoadGameBrowser(who - 1, 0);
                attemptLoadGame = 1;
            }
            return;
        case 16:
            if (sel == 2 && !(MC_GameConfig.f00 & 2))
                break;
            if (sel == 1 && !(MC_GameConfig.f00 & 1))
                break;
            menuNm_00484BA0 = 17;
            gameDifficulty = sel + 1;
            if (gameDifficulty == 1) {
                statusPtr = &playerSelectSuccessful;
                netGameLaunchInfo.flags |= 2;
                launchPlayerSelect();
            } else {
                statusPtr = &MC_LastModeSuccessful;
                netGameLaunchInfo.flags |= 4;
                MC_ChangePlayers(0, textGetString("net_playersetup"), 1, 0, 1);
            }
            break;
        case 20:
            if (sel < 4) {
                if (sel >= 0) {
                    nmPlayers = sel + 1;
                    menu_00484BA4 = difficultyMenu;
                    menuNm_00484BA0 = 21;
                    menuSetPos(menu_00484BA4, 0);
                }
            }
            break;
        case 21:
            if (sel == 2 && !(MC_GameConfig.f00 & 2))
                break;
            if (sel == 1 && !(MC_GameConfig.f00 & 1))
                break;
            gameDifficulty = sel + 1;
            if (sel == 0) {
                playerSelectEnforce = 1;
                playerSelectCount = nmPlayers;
                curFocus = 0;
                gamePause = 0;
                playerSelectStartPlayer = 0;
                playerSelectExitMessage = textGetString("selectExit");
                strcpy(playerSelectNextName, "kelsel");
                strcpy(playerSelectPrevName, "");
                gameResetGameState();
                engineSetDisplayDisable(10);
                engineSyncVBlank();
                frontEndCleanUp(0);
                strcpy(levelName, "kelsel");
                levelName[0x50] = -1;
                return;
            }
            if (nmPlayers == 1)
                MC_ChangePlayers(curFocus, textGetString("MemcardImportPlayer"), nmPlayers, 1, 1);
            else
                MC_ChangePlayers(curFocus, textGetString("MemcardImportPlayers"), nmPlayers, 1, 1);
            break;
        case 50:
            if (!strcmp(menu_00484BA4[sel].name, "menu_controls")) {
                menu_00484BA4 = preConfigure_004289D0;
                menuNm_00484BA0 = 51;
            } else if (!strcmp(menu_00484BA4[sel].name, "menu_comm")) {
                menu_00484BA4 = commMenu_00428960;
                menuNm_00484BA0 = 52;
                gamePushConfig();
            }
            break;
        case 51:
            frontendInitControllerConfig(sel);
            menuNm_00484BA0 = 55;
            break;
        }
        if (old != menu_00484BA4)
            menuSetPos(menu_00484BA4, 0);
    }
    int back = 0;
    for (int i = 0; i < 1; i++) {
        if (pad[i].pressed & padBackButton) {
            back = i + 1;
            break;
        }
    }
    if (back && !paramRunning()) {
        if (menuNm_00484BA0)
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_back.anm"), 0, 1.0f);
        if (!menuNm_00484BA0) {
            startMenuState_00484BDC = 0;
            return;
        }
        expWarnAlpha = 0;
        int up = menuNm_00484BA0 - 1;
        switch (menuNm_00484BA0) {
        case 1:
            menu_00484BA4 = frontMenu;
            break;
        case 2:
            if (coreBeenInSRS) {
                menuModeRebootQuestion = 1;
                up = menuNm_00484BA0;
            } else {
                menu_00484BA4 = gameTypeMenu;
            }
            break;
        case 10:
        case 15:
            menu_00484BA4 = menuNetClientServer;
            up = 2;
            break;
        case 11:
        case 12:
            menu_00484BA4 = menuNetImportOrNewPlayer;
            up = 10;
            break;
        case 16:
        case 17:
        case 18:
            menu_00484BA4 = menuNetImportOrNewGame;
            up = 15;
            break;
        case 20:
            menu_00484BA4 = gameTypeMenu;
            up = 1;
            break;
        case 13:
            menu_00484BA4 = difficultyMenu;
            break;
        case 21:
            menu_00484BA4 = playerMenu;
            break;
        case 50:
            up = 55;
            break;
        case 51:
            menu_00484BA4 = optionMenu_00428880;
            up = 50;
            break;
        case 60:
            stopCredits();
            up = 0;
            break;
        }
        menuNm_00484BA0 = up;
    }
}

// Restarts the credits: the music of the main menu plays again and the main menu is the current one.
void stopCredits(void)
{
    soundFadeStream(0);
    creditsPosY = 0x1C0;
    endTimer = 1;
    endInit = 0;
    lineShift = 0;
    frontEndStartInCredits = 0;
    soundStartGlobalMusic("mx_mainmenu_l.vag", 1);
    menuNm_00484BA0 = 0;
    menu_00484BA4 = frontMenu;
}

// Leaves the front end: its task is removed and the camera goes back to the game's mode.
void frontEndCleanUp(int suspend)
{
    cutStop();
    engineRemoveTask(runFrontEnd);
    gameCam->SetMode(1);
    frontEndRunning = 0;
    frontEndSuspend = suspend;
    hudNoDraw = 0;
    attemptLoadGame = 0;
}

// Starts a network game from the lobby: the display is blanked for a moment and the launch information is reset.
void startNetLaunch(void)
{
    netAttemptLaunch = 1;
    netBroadCastStart = 0;
    engineSetDisplayDisable(10);
    engineSyncVBlank();
    netInit();
    netGameLaunchInfo.hostIndex = 0;
    netStartNetworkGameInit();
}

// Prepares the controller configuration screen of the front end for player `focus`.
void frontendInitControllerConfig(int focus)
{
    curFocus = focus;
    gameNoDraw = 1;
    frontendControllerConfigRunning = 1;
    curSel = 0;
    newSel = 0;
    t_00484C80 = 0;
    configMode = 0;
    inGameConfigShuttingDown = 0;
    askedForConfigLoad = 0;
    configLumpLoaded = 0;
    initializedLump = 0;
    myLumpBuffer = 0;
    finishFrameCount = 0;
    texturePrepareToLockCacheBuffer();
}

// Opens the front end in the menu where a network game is chosen as client or server.
void frontEndStartInNetMenu(void)
{
    isNetGame = 1;
    menuNm_00484BA0 = 2;
    menu_00484BA4 = menuNetClientServer;
    memset(&netGameLaunchInfo, 0, sizeof(netGameLaunchInfo));
}

// Starts the front end: the main menu (or the one of the load browser after a failed memory card mode), the credits when
// `credits` is set, the front end's task and its resources.
void frontEndInit(int credits)
{
    MC_GetReadyForMainMenu();
    netNetworkMode = 0;
    hudNoDraw = nmPlayers = 1;
    musicPlaying = 0;
    if (!frontEndSuspend) {
        if (attemptLoadGame && !MC_LastModeSuccessful) {
            if (menuNm_00484BA0)
                menuNm_00484BA0 = 15;
            attemptLoadGame = 0;
            MC_LoadGameBrowser(0, 1);
        } else {
            menu_00484BA4 = frontMenu;
            menuSetPos(frontMenu, 0);
            menuNm_00484BA0 = 0;
        }
    }
    padInitPadIndexMap();
    autodemoTimer = 0;
    strcpy(levelName, "intro");
    levelName[0x50] = -1;
    frontEndStartInCredits = credits;
    frontendControllerConfigRunning = 0;
    frontEndRunning = 1;
    lineShift = 0;
    expWarnAlpha = 0;
    gamePause = 0;
    gameNoDraw = 0;
    floorDrawEnable = 1;
    objectDrawEnable = 1;
    frontEndSuspend = 0;
    engineAddTask(runFrontEnd, 0x19, "frontend", 0);
    if (frontEndStartInCredits) {
        creditsPosY = 0x1C0;
        menu_00484BA4 = creditMenu;
        menuNm_00484BA0 = 0x3C;
    } else {
        engineHoldMpeg = 1;
        emergencyMusicWaitAbort = 0;
    }
    lumpLoad("fx.lmp");
    lumpLoad("frontend.lmp");
}

// Leaves the front end for the player selection screen, which starts with one player and the "exit to menu" message.
void launchPlayerSelect(void)
{
    cutStop();
    engineRemoveTask(runFrontEnd);
    gameCam->SetMode(1);
    frontEndRunning = 0;
    strcpy(playerSelectNextName, "");
    strcpy(playerSelectPrevName, "");
    frontEndSuspend = 1;
    hudNoDraw = 0;
    attemptLoadGame = 0;
    playerSelectExitMessage = textGetString("exitToMenuMsg");
    playerSelectCount = 1;
    playerSelectStartPlayer = 0;
    playerSelectEnforce = 0;
    scriptSetGameState("needPlayers", 1);
    engineSetDisplayDisable(10);
    engineSyncVBlank();
    strcpy(levelName, "kelsel2");
    levelName[0x50] = -1;
}

extern int engineDisplayDisable;
extern char *configStrings[9];
extern int buttonValues[14];
int lumpAdd(void *lump, char *name);
void coreStartLoading(void);
void gameSetDefaultGameConfig(int who);
char *textureLockCacheBuffer(void);
void textureReleaseCacheBuffer(void);
// frontendRunControllerConfig is in controllerconfig.cpp.

// Fills the strings the launch screen shows about the game being started (the level's name, the
// host's character name and race, the difficulty in brackets after the level, each cut to the width of the screen with "...")
// into netGameLaunchInfo, from the character chosen on this machine (the player select entry when joining, the memory card's
// character when loading a game, the ram character otherwise). The character is a PlayerGold on the stack.
void setSRSInfo(void)
{
    static char *raceStrings[] = {"RaceBarbarianMale", "RaceBarbarianFemale", "RaceWoodElfMale", "RaceWoodElfFemale", "RaceHighElfMale",
        "RaceHighElfFemale", "RaceEruditeMale", "RaceEruditeFemale", "RaceDarkElfMale", "RaceDarkElfFemale"};
    char name[0x100];
    int info0 = 1, difficulty = 1;
    PlayerGold g;
    sprintf(netGameLaunchInfo.title, "Kelethin");
    if (netGameLaunchInfo.flags & 2) {
        strcpy(netGameLaunchInfo.hostName, (char *)playerSelectInfo);
        strcpy(netGameLaunchInfo.hostRace, raceStrings[(signed char)((char *)playerSelectInfo)[0x20]]);
        netGameLaunchInfo.hostLevel = 1;
    } else {
        if (netGameLaunchInfo.flags & 4) {
            MC_ByteCopy(&g, MC_GetTempPlayerStorage(0), 0x5DB0);
            difficulty = gameDifficulty;
        } else {
            MC_ByteCopy(&g, MC_GetRamPlayerPtr(0), 0x5DB0);
            MC_GetNetGameInfo(&info0, &difficulty, name);
            sprintf(netGameLaunchInfo.title, "%s", name);
        }
        strcpy(netGameLaunchInfo.hostName, g.name);
        strcpy(netGameLaunchInfo.hostRace, raceStrings[g.texIndex]);
        netGameLaunchInfo.hostLevel = g.level;
    }
    if (difficulty >= 2) {
        char text[0x80];
        sprintf(text, "(%s)", difficulty == 2 ? "Courageous" : "Champion");
        strcat(text, netGameLaunchInfo.title);
        strcpy(netGameLaunchInfo.title, text);
    }
    if (strlen(netGameLaunchInfo.title) >= 0x17) {
        netGameLaunchInfo.title[0x16] = 0;
        strcat(netGameLaunchInfo.title, "...");
    }
    if (strlen(netGameLaunchInfo.hostName) >= 10) {
        netGameLaunchInfo.hostName[9] = 0;
        strcat(netGameLaunchInfo.hostName, "...");
    }
}
