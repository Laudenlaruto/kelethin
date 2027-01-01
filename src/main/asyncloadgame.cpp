// asyncLoadGame (unit main/convertPointersToIndicies): the memory card state machine behind loading a saved game: configure, browse,
// fade out, read the slot into the texture cache buffer, copy it to the RAM slot, load it and fade back in.
#include "../ptrint.h"
#include "pad.h"
#include "savegame.h"

struct SlotBuf {
    char b[0xB29C8];
};

extern int ranConfig;
extern int ranBrowser;
extern int syncState;
extern int browserSlot;
extern int errorCondition;
extern int flareAlpha_00486CB0;
extern int flareDelta_00486CB4;
extern char frontEndWasRunning;
extern char fullLaunchOK;
extern char MC_SavingOrLoading;
extern char MC_LastModeSuccessful;
extern char floorDrawEnable;
extern char objectDrawEnable;
extern char whichPad;
extern int gameNoDraw;
extern int gameBailFromGameLoop;
extern int actionCoolOff;
extern int coreClearColor;
extern int padBackButton;
extern int padBackButtonFontChar;
extern SlotBuf *localBuffer_1170 asm("localBuffer.1170");
extern int oldClearColor_1171 asm("oldClearColor.1171");
extern struct pad netLocalPad[];
extern AlignedDirEntry sortedDir[];
extern AlignedDirEntry quickLoadStamp;
extern SlotBuf ramSlot;
extern char loadName[];
extern unsigned short hudFooterUni[];

extern "C" int strcmp(const char *, const char *);
unsigned short *textGetString(char *name);
int runConfigure(int mode, unsigned short *title, int arg);
int runBrowser(unsigned short *title);
void newMode(int a, int b);
void popPause(int a);
void frontEndCleanUp(int a);
void hudResetFadeScreen(int a);
int hudFadeScreen(int a);
void prepareBrowserUndo(void);
void undoBrowser(void);
void startProgress(void);
void drawProgress(void);
int MCA_Busy(void);
void MCA_Cmd(int a, ptrint b, int c, ptrint d);
void textureReleaseCacheBuffer(void);
void texturePrepareToLockCacheBuffer(void);
SlotBuf *textureLockCacheBuffer(void);
void resetWithClose(void);
void coreStartLoading(void);
void loadRamSlot(void);
void gameGetFullLevelName(char *buf);
void padInitPadIndexMap(void);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void memcardTitle(unsigned short *buf);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);

void asyncLoadGame(void)
{
    unsigned short title[0x100];
    char name[0x40];

again:
    if (ranConfig == 0) {
        int r = runConfigure(0, textGetString("menu_loadgame"), 0);
        if (r == -1) {
            ranConfig = 1;
            goto cancel;
        }
        if (r != 1)
            return;
        ranConfig = r;
    }
    if (ranBrowser == 0) {
        int r = runBrowser(textGetString("MemcardLoad"));
        switch (r) {
        case -1:
            goto cancel;
        case -2:
            ranConfig = 0;
            goto again;
        case 0:
            return;
        case 1:
            ranBrowser = r;
            flareDelta_00486CB4 = 0x10;
            syncState = 0;
            if (frontEndWasRunning != 0 && fullLaunchOK != 0)
                frontEndCleanUp(0);
            hudResetFadeScreen(0);
            prepareBrowserUndo();
            quickLoadStamp = sortedDir[browserSlot];
            startProgress();
            break;
        }
    }
    if (syncState != 9)
        drawProgress();
    flareAlpha_00486CB0 += flareDelta_00486CB4;
    if (flareAlpha_00486CB0 > 0x80)
        flareAlpha_00486CB0 = 0x80;
    if (flareAlpha_00486CB0 < 0)
        flareAlpha_00486CB0 = 0;
    if (MCA_Busy() != 0)
        return;
    if (errorCondition != 0 && syncState != 9) {
        if (localBuffer_1170 != 0)
            textureReleaseCacheBuffer();
        resetWithClose();
        coreStartLoading();
        syncState = 9;
    }
    MC_SavingOrLoading = 1;
    switch (syncState) {
    case 0:
        if (hudFadeScreen(8) == 0x80) {
            gameNoDraw = 1;
            oldClearColor_1171 = coreClearColor;
            coreClearColor = 0x80000000;
            localBuffer_1170 = 0;
            floorDrawEnable = 0;
            objectDrawEnable = 0;
            hudResetFadeScreen(0);
            syncState++;
        }
        break;
    case 1:
        if (flareAlpha_00486CB0 == 0x80) {
            texturePrepareToLockCacheBuffer();
            syncState++;
        }
        break;
    case 2:
        localBuffer_1170 = textureLockCacheBuffer();
        if (localBuffer_1170 != 0) {
            MCA_Cmd(0, (ptrint)quickLoadStamp.name, 1, 0);
            MCA_Cmd(3, (ptrint)localBuffer_1170, 0xB29C8, 0);
            MCA_Cmd(1, 0, 0, 0);
            syncState++;
        }
        break;
    case 3:
        flareDelta_00486CB4 = -0x10;
        if (flareAlpha_00486CB0 == 0)
            syncState++;
        break;
    case 4:
        ramSlot = *localBuffer_1170;
        textureReleaseCacheBuffer();
        coreClearColor = oldClearColor_1171;
        gameNoDraw = 0;
        floorDrawEnable = 1;
        objectDrawEnable = 1;
        if (fullLaunchOK == 0) {
            MC_LastModeSuccessful = 1;
            frontEndWasRunning = -1;
            MC_SavingOrLoading = 0;
            popPause(0);
            newMode(-1, 0);
            coreStartLoading();
            return;
        }
        loadRamSlot();
        syncState++;
        break;
    case 5:
        gameGetFullLevelName(name);
        if (strcmp(name, loadName) == 0) {
            popPause(1);
            newMode(-1, 0);
            MC_SavingOrLoading = 0;
            frontEndWasRunning = -1;
            MC_LastModeSuccessful = 1;
            padInitPadIndexMap();
        }
        break;
    case 9:
        usprintf(hudFooterUni, textGetString("MemcardBack"), (float)padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        memcardTitle(title);
        hudShowMsg(title, textGetString("MemcardCantLoad"), hudFooterUni, 0x80, 0, 0);
        if (netLocalPad[whichPad].pressed & padBackButton) {
            if (frontEndWasRunning != 0)
                gameBailFromGameLoop = 1;
            actionCoolOff = 0xF;
            frontEndWasRunning = -1;
            floorDrawEnable = 1;
            objectDrawEnable = 1;
            coreClearColor = oldClearColor_1171;
            MC_SavingOrLoading = 0;
            gameNoDraw = 0;
            undoBrowser();
            newMode(-1, 0);
            popPause(0);
        }
        break;
    }
    return;
cancel:
    newMode(-1, 0);
    popPause(0);
}
