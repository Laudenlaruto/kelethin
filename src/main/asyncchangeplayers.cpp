// asyncChangePlayers (unit main/convertPointersToIndicies): the menu that adds, imports and removes players: a box per controller, a memory card
// browser to import from, and the hand-over to the character selection.
#include "../ptrint.h"
#include "net.h"
#include "select.h"
#include "pad.h"
#include "savegame.h"

struct Font;
struct _texture;

struct AnimationHeader;
struct playerStruct;

extern PlayerGold tempPlayerStruct[];
extern PlayerGold tempBuffer[];
extern Point3 playerChangeOldPos[];
extern short playerChangeOldYaw[4];
extern int playerStatus[];              // per controller: 0 free, 1 plays, 2 new, 3 imported
extern int playerRace[];
extern struct pad pad[];
extern struct pad netLocalPad[];
extern sceMcTblGetDir sortedDir[];
extern InfoHeader slotInfoHeaders[];
extern signed char MC_FrontEndImport;
extern signed char pcNmPlayers;
extern signed char pcLaunch;
extern signed char whichPad;
extern signed char pauseStackPos;
extern signed char pauseStack[8];
extern char particlesPaused;
extern char keepPlayerPositions;
extern char MC_LastModeSuccessful;
extern signed char playerSelectSuccessful;
extern signed char playerSelectStartPlayer;
extern char playerSelectCount;
extern char playerSelectEnforce;
extern char playerSelectPrevName[];
extern char playerSelectNextName[];
extern unsigned short *playerSelectExitMessage;
extern unsigned short *pcTitle;
extern int gamePause;
extern int gameControlPaused;
extern int frontEndRunning;
extern int asyncMode;
extern int oldAsyncMode;
extern int syncState;
extern int flareAlpha_00486CB0;
extern int flareDelta_00486CB4;
extern int delayCount;
extern int drawFrameNm;
extern int browserSlot;
extern int errorCondition;
extern int lastCardPort;
extern int lastCardSlot;
extern int MCA_Port;
extern int MCA_Slot;
extern int MCA_Result;
extern int MCA_FileOpen;
extern int padAcceptButton;
extern int padAcceptButtonFontChar;
extern int padBackButton;
extern int padBackButtonFontChar;
extern unsigned short hudHeaderUni[];
extern unsigned short hudFooterUni[];
extern char *raceStrings[10];
extern char *texStrings[10];
extern Font *smallFont;
extern char levelName[];

extern "C" char *strchr(const char *, int);
unsigned short *textGetString(char *name);
void ustrcpy(unsigned short *dst, unsigned short *src);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
unsigned short *memcardTitle(unsigned short *buf);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float v);
void *lumpFindResource(char *lump, char *name);
int runConfigure(int mode, unsigned short *title, int arg);
int runBrowser(unsigned short *title);
void loadPlayerInfo(int n, int *words, playerStruct *players);
int MCA_Busy(void);
void MCA_Cmd(int a, ptrint b, int c, ptrint d);
int MCA_Sync(int *p);
void MCA_Reset(void);
void gameGetFullLevelName(char *buf);
void gameResetGameState(void);
void scriptSetGameState(char *name, int value);
void engineSetDisplayDisable(int n);
int engineSyncVBlank(void);
void frontEndCleanUp(int a);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd(void);
void fontColor(unsigned int color, int a, int b);
void fontPrintu(int x, int y, unsigned short *text, int color);
void fontPrintCentered(int x, int y, char *text, int color);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
int fontPrintWrapCentered(int cx, int y, char *text, int maxWidth, int clipTop, int clipBottom, int lineHeight);
int fontPrintWrapCenteredu(int x, int y, unsigned short *text, int w, int a, int b, int c);
void textureDrawBorder(int x, int y, int w, int h, int color, unsigned int flags, char *unused, int a, int b);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);
unsigned int playerGetMarkerColor(int player, int alpha);

static inline void newMode(int mode, int keep)
{
    if (keep == 0)
        oldAsyncMode = asyncMode;
    asyncMode = mode;
    syncState = 0;
}

static inline void popPause(int clear)
{
    char v;
    if (netNetworkMode == 0) {
        pauseStackPos--;
        if (clear != 0)
            pauseStack[pauseStackPos] = 0;
        v = pauseStack[pauseStackPos];
        gamePause = v;
        if (frontEndRunning == 0)
            particlesPaused = pauseStack[pauseStackPos];
        if (v == 0)
            gameControlPaused = 60;
    }
}

static inline void pushPause()
{
    if (netNetworkMode == 0) {
        pauseStack[pauseStackPos] = gamePause;
        pauseStackPos++;
        if (frontEndRunning == 0) {
            particlesPaused = 1;
            gamePause = 1;
        }
    }
}

static inline void savePlayerPositions()
{
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].creature) {
            playerChangeOldPos[i] = player[i].creature->pos;
            playerChangeOldYaw[i] = player[i].creature->heading;
        }
    }
}

#define COLOR(r, g, b, a) ((b) | ((g) << 8) | ((r) << 16) | ((a) << 24))
#define PLAY(name) soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), 0, 1.0f)

void asyncChangePlayers(void)
{
    static char lname[0x80];
    static int curPlayer, glowOffset, needReset, importPlayerCount;
    static int curImportPlayer = 0;
    static int originalPort, originalSlot;
    static int boxWidth = 300, boxHeight = 220;
    int mode = -1;
    unsigned short *msg = 0;
    PlayerGold *imported = tempBuffer;
    char number[0x100];
    unsigned short text[0x100];
    int i;

    if (drawFrameNm & 0x20)
        glowOffset++;
    else
        glowOffset--;
    if (syncState != 2 && syncState != 3) {
        flareAlpha_00486CB0 += flareDelta_00486CB4;
        if (flareAlpha_00486CB0 >= 0x80)
            flareAlpha_00486CB0 = 0x7F;
        else if (flareAlpha_00486CB0 < 0)
            flareAlpha_00486CB0 = 0;
    }
    int pressed = pad[whichPad].pressed;
    int repeated = pad[whichPad].repeat;
    hudFooterUni[0] = 0;
    ustrcpy(hudHeaderUni, pcTitle);
    switch (syncState) {
    case 0:
        curPlayer = 0;
        mode = 0;
        for (i = 0; i < 4; i++) {
            if (player[i].creature || (!MC_FrontEndImport && i < nmPlayers)) {
                playerStatus[i] = 1;
                playerRace[i] = player[i].texIndex;
            } else {
                playerStatus[i] = 0;
                playerRace[i] = -1;
            }
        }
        glowOffset = 32;
        flareDelta_00486CB4 = 8;
        originalPort = MCA_Port;
        originalSlot = MCA_Slot;
        syncState++;
        needReset = 0;
        delayCount = 0;
        flareAlpha_00486CB0 = 0;
        break;
    case 1: {
        mode = 0;
        boxHeight = 211;
        boxWidth = pcNmPlayers * 80 + 292;
        int canDelete = 0;
        int count = 0;
        int canCreate = 0;
        for (i = 0; i < 4; i++) {
            if (playerStatus[i])
                count++;
        }
        if (MC_FrontEndImport) {
            if (count != pcNmPlayers)
                usprintf(hudFooterUni, textGetString("MemcardImportBack"), 124.0f, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
            else
                usprintf(hudFooterUni, textGetString("ImportAcceptBack"), 124.0f, padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0);
        } else if (count >= 2 && playerStatus[curPlayer]) {
            canDelete = 1;
            usprintf(hudFooterUni, textGetString("ImportDeleteAcceptBack"), 124.0f, 125.0f, padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0);
        } else if (!playerStatus[curPlayer]) {
            usprintf(hudFooterUni, textGetString("NewImportAcceptBack"), 124.0f, padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0);
            canCreate = 1;
            hudFooterUni[0] = 133;
        } else {
            usprintf(hudFooterUni, textGetString("ImportAcceptBack"), 124.0f, padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0);
        }
        int p = curPlayer;
        if (flareDelta_00486CB4 > 0) {
            if (repeated & 0x408000) {
                while (p != 0) {
                    PLAY("menu_main_toggle.anm");
                    p--;
                    if (netLocalPad[p].timeout)
                        break;
                }
            }
            if (repeated & 0x802000) {
                while (p < pcNmPlayers - 1) {
                    PLAY("menu_main_toggle.anm");
                    p++;
                    if (netLocalPad[p].timeout)
                        break;
                }
            }
            if (netLocalPad[p].timeout)
                curPlayer = p;
            if ((pressed & padAcceptButton) && (!MC_FrontEndImport || count == pcNmPlayers)) {
                PLAY("menu_main_accept.anm");
                syncState = 11;
            } else if (pressed & padBackButton) {
                flareDelta_00486CB4 = -16;
            } else if (pressed & 0x10) {
                syncState = 2;
                PLAY("menu_main_accept.anm");
            } else if (canDelete && (pressed & 0x80)) {
                syncState = 6;
                PLAY("menu_main_accept.anm");
            } else if (canCreate && (pressed & 8)) {
                PLAY("menu_main_accept.anm");
                syncState = 7;
                if (frontEndRunning) {
                    frontEndCleanUp(1);
                    strcpy(playerSelectNextName, "");
                    strcpy(playerSelectPrevName, "");
                    playerSelectExitMessage = textGetString("selectExitInGame");
                } else {
                    savePlayerPositions();
                    gameGetFullLevelName(playerSelectNextName);
                    gameGetFullLevelName(playerSelectPrevName);
                    playerSelectExitMessage = textGetString("selectExitInGame");
                }
                scriptSetGameState("needPlayers", 1);
                playerSelectCount = 1;
                playerSelectStartPlayer = p;
                playerSelectEnforce = 0;
                engineSetDisplayDisable(10);
                engineSyncVBlank();
                strcpy(levelName, "kelsel2");
                levelName[80] = -1;
                gameCam->Push();
                popPause(0);
            }
        } else if (flareAlpha_00486CB0 == 0) {
            syncState = 10;
        }
        break;
    }
    case 2: {
        mode = 5;
        int r = runConfigure(0, textGetString("MemcardChangePlayers"), 1);
        if (r == 1)
            syncState = 3;
        else if (r == -1)
            syncState = 1;
        break;
    }
    case 3: {
        mode = 5;
        int r = runBrowser(textGetString("MemcardChangePlayers"));
        if (r == -1) {
            flareDelta_00486CB4 = 8;
            syncState = 1;
        } else if (r == 1) {
            importPlayerCount = slotInfoHeaders[browserSlot].players;
            MCA_Cmd(0, (ptrint)sortedDir[browserSlot].name, 1, 0);
            loadPlayerInfo(importPlayerCount, 0, (playerStruct *)tempBuffer);
            MCA_Cmd(1, 0, 0, 0);
            syncState = 4;
            flareDelta_00486CB4 = 8;
            curImportPlayer = -1;
            flareAlpha_00486CB0 = 0;
        }
        break;
    }
    case 4:
        if (MCA_Busy()) {
            mode = 5;
            flareAlpha_00486CB0 = 0;
            break;
        }
        if (MCA_Result < 0) {
            MCA_Reset();
            if (MCA_FileOpen) {
                MCA_Cmd(1, 0, 0, 0);
                MCA_Sync(&errorCondition);
            }
            syncState = 9;
        }
        if (curImportPlayer == -1)
            curImportPlayer = 0;
        mode = 3;
        boxWidth = importPlayerCount * 80 + 300;
        boxHeight = 245;
        if ((repeated & 0x408000) && curImportPlayer)
            curImportPlayer--;
        else if ((repeated & 0x802000) && curImportPlayer < importPlayerCount - 1)
            curImportPlayer++;
        if (flareDelta_00486CB4 > 0) {
            if (pressed & padAcceptButton)
                syncState = 5;
            else if (pressed & padBackButton)
                flareDelta_00486CB4 = -16;
        } else if (flareAlpha_00486CB0 == 0) {
            syncState = 3;
        }
        break;
    case 5:
        if (playerStatus[curPlayer] == 1)
            mode = 1;
        if ((pressed & padAcceptButton) || playerStatus[curPlayer] != 1) {
            tempPlayerStruct[curPlayer] = imported[curImportPlayer];
            tempPlayerStruct[curPlayer].creature = 0;
            playerRace[curPlayer] = tempPlayerStruct[curPlayer].texIndex;
            playerStatus[curPlayer] = 3;
            needReset = syncState = 1;
        } else if (pressed & padBackButton) {
            syncState = 4;
        }
        break;
    case 6:
        mode = 0;
        if (playerStatus[curPlayer] == 1)
            mode = 1;
        if ((pressed & padAcceptButton) || playerStatus[curPlayer] != 1) {
            playerStatus[curPlayer] = 0;
            playerRace[curPlayer] = -1;
            needReset = syncState = 1;
        } else if (pressed & padBackButton) {
            syncState = 1;
        }
        break;
    case 7: {
        char level[0x80];
        mode = 5;
        gameGetFullLevelName(level);
        if (levelName[0] == 0 && strcmp(level, playerSelectNextName) == 0) {
            if (playerSelectSuccessful) {
                playerStatus[curPlayer] = 2;
                playerRace[curPlayer] = playerSelectInfo[playerSelectStartPlayer].target;
                needReset = 1;
            }
            syncState = 1;
            pushPause();
        } else {
            keepPlayerPositions = 1;
        }
        break;
    }
    case 8:
        break;
    case 9:
        mode = 6;
        flareAlpha_00486CB0 = 0x7F;
        if (pressed & padBackButton)
            syncState = 1;
        break;
    case 10:
        mode = 5;
        lastCardPort = MCA_Port = originalPort;
        lastCardSlot = MCA_Slot = originalSlot;
        popPause(0);
        newMode(-1, 0);
        break;
    case 11:
        mode = 5;
        MC_LastModeSuccessful = 1;
        lastCardPort = MCA_Port = originalPort;
        lastCardSlot = MCA_Slot = originalSlot;
        popPause(0);
        if (!pcLaunch) {
            newMode(-1, 0);
        } else if (needReset) {
            if (MC_FrontEndImport) {
                gameResetGameState();
                engineSetDisplayDisable(10);
                engineSyncVBlank();
                frontEndCleanUp(0);
                strcpy(lname, "kelethin");
            } else {
                keepPlayerPositions = 1;
                gameGetFullLevelName(lname);
                savePlayerPositions();
            }
            strcpy(levelName, lname);
            levelName[80] = -1;
            syncState = 12;
        } else {
            delayCount = 0;
            newMode(-1, 0);
        }
        break;
    case 12: {
        char level[0x100];
        gameGetFullLevelName(level);
        if (strcmp(level, lname) == 0)
            newMode(-1, 0);
        break;
    }
    }

    char name[0x100];
    int x;
    if (mode == 1) {
        usprintf(hudFooterUni, textGetString("MemcardContinueBack"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        usprintf(text, textGetString("MemcardImportWarn"), curPlayer + 1, 0, 0, 0, 0, 0, 0, 0);
        msg = text;
    } else if (mode == 0) {
        int left = 330 - pcNmPlayers * 131 / 2;
        for (i = 0; i < pcNmPlayers; i++) {
            int r, g, b;
            if (i == curPlayer) {
                b = r = g = glowOffset + 96;
            } else {
                r = 64;
                g = 64;
                b = 64;
            }
            x = left + i * 131;
            fontStart(smallFont, 6, (flareAlpha_00486CB0 << 24) | 0x323C3C, -1);
            usprintf(text, textGetString("MemcardImportPWho"), i + 1, 0, 0, 0, 0, 0, 0, 0);
            fontPrintCenteredu(x + 55, 105, text, 1000000);
            fontEnd();
            textureDrawBorder(x, 135, 112, 105, 6, COLOR(r, g, b, flareAlpha_00486CB0), 0, 1, 0);
            if (playerStatus[i]) {
                textureDrawColor((_texture *)lumpFindResource("hud.lmp", texStrings[playerRace[i]]), x + 6, 136, 6,
                                 COLOR(r, g, b, flareAlpha_00486CB0));
            } else {
                textureDrawBorder(x, 135, 112, 108, 6, COLOR(r, g, b, flareAlpha_00486CB0), 0, 0, 1);
            }
            fontStart(smallFont, 6, (flareAlpha_00486CB0 << 24) | 0x323C3C, -1);
            if (!netLocalPad[i].timeout) {
                fontPrintWrapCenteredu(x + 55, 250, textGetString("MemcardImportNoControllerPost"), 117, -100, 580, 21);
            } else if (playerStatus[i]) {
                if (frontEndRunning)
                    fontColor((flareAlpha_00486CB0 << 24) | 0x235657, -1, 0);
                else
                    fontColor(playerGetMarkerColor(i, flareAlpha_00486CB0), -1, 0);
                if (playerStatus[i] == 1)
                    strcpy(name, player[i].name);
                else if (playerStatus[i] == 2)
                    strcpy(name, playerSelectInfo[i].name);
                else if (playerStatus[i] == 3)
                    strcpy(name, tempPlayerStruct[i].name);
                if (strchr(name, ' ') == 0 || strchr(name, ' ') - name >= 13)
                    strcpy(name + 15, "...");
                fontPrintWrapCentered(x + 55, 250, name, 105, -100, 580, 15);
            } else {
                fontPrintWrapCenteredu(x + 55, 250, textGetString("MemcardImportAvailablePost"), 117, -100, 580, 21);
            }
            fontEnd();
        }
    } else if (mode == 3) {
        ustrcpy(hudHeaderUni, textGetString("MemcardImportAvail"));
        usprintf(hudFooterUni, textGetString("MemcardImportBack"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        int left = 380 - importPlayerCount * 60;
        int y = 98;     // the picture's top is 3 higher, the name 101 lower
        int h = 18;     // the height of a line
        fontStart(smallFont, 6, (flareAlpha_00486CB0 << 24) | 0x235657, -1);
        fontPrintu(left - 103, y + 101 + h * 2, textGetString("MemcardRace"), 1000000);
        fontPrintu(left - 103, y + 101 + h * 4, textGetString("MemcardLevel"), 1000000);
        fontPrintu(left - 103, y + 101 + h * 5, textGetString("MemcardExp"), 1000000);
        fontPrintu(left - 103, y + 101 + h * 6, textGetString("MemcardGold"), 1000000);
        fontPrintu(left - 103, y + 101 + h * 7, textGetString("MemcardHealth"), 1000000);
        fontEnd();
        for (i = 0; i < importPlayerCount; i++) {
            int glow = 64;
            if (i == curImportPlayer)
                glow = glowOffset + 96;
            x = left + i * 120;
            textureDrawBorder(x - 6, y - 4, 112, 105, 6, COLOR(glow, glow, glow, flareAlpha_00486CB0), 0, 1, 0);
            if (i < importPlayerCount)
                textureDrawColor((_texture *)lumpFindResource("hud.lmp", texStrings[imported[i].texIndex]), x, y - 3, 6,
                                 COLOR(glow, glow, glow, flareAlpha_00486CB0));
            fontStart(smallFont, 6, (flareAlpha_00486CB0 << 24) | 0x235657, -1);
            if (i >= importPlayerCount) {
                fontPrintCenteredu(x + 50, y + 101, textGetString("MemcardImportNotPresent"), 1000000);
            } else {
                strcpy(name, imported[i].name);
                if (strchr(name, ' ') == 0 || strchr(name, ' ') - name >= 13)
                    strcpy(name + 15, "...");
                fontPrintWrapCentered(x + 50, y + 101, name, 117, -100, 580, 21);
                fontColor((flareAlpha_00486CB0 << 24) | 0x323C3C, -1, 0);
                ustrcpy(text, textGetString(raceStrings[imported[i].texIndex]));
                fontPrintWrapCenteredu(x + 50, y + 101 + h * 2, text, 117, -100, 580, 18);
                sprintf(number, "%d", imported[i].level);
                fontPrintCentered(x + 50, y + 101 + h * 4, number, 10000);
                sprintf(number, "%d", imported[i].experience);
                fontPrintCentered(x + 50, y + 101 + h * 5, number, 10000);
                sprintf(number, "%d", imported[i].gold);
                fontPrintCentered(x + 50, y + 101 + h * 6, number, 10000);
                if (imported[i].hp == 100.0f)
                    sprintf(number, "%3.0f", imported[i].hp);
                else
                    sprintf(number, "%2.0f", imported[i].hp);
                fontPrintCentered(x + 50, y + 101 + h * 7, number, 10000);
            }
            fontEnd();
        }
    } else if (mode == 6) {
        memcardTitle(hudHeaderUni);
        usprintf(hudFooterUni, textGetString("MemcardBack"), padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        usprintf(text, textGetString("MemcardNotFound"), 137.0f, 0, 0, 0, 0, 0, 0, 0);
        msg = text;
    }
    if (mode != 5)
        hudShowMsg(hudHeaderUni, msg, hudFooterUni, flareAlpha_00486CB0, boxWidth, boxHeight);
}
