// asyncSaveGame (unit main/convertPointersToIndicies): the memory card state machine behind saving a game: configure, browse for the
// slot, pick the file name, snapshot the game to the RAM slot, write it, then wait for the player to confirm.
#include "../ptrint.h"
#include "pad.h"
#include "savegame.h"


extern int ranConfig;
extern int ranBrowser;
extern int syncState;
extern int browserSlot;
extern int sortedDirCount;
extern int errorCondition;
extern int flareAlpha_00486CB0;
extern int flareDelta_00486CB4;
extern char configFormatted;
extern char MC_SavingOrLoading;
extern char MC_LastModeSuccessful;
extern char MC_KickProtect;
extern char whichPad;
extern signed char netNetworkMode;
extern signed char cutMode;
extern int actionCoolOff;
extern int gameControlPaused;
extern int padBackButton;
extern int padAcceptButton;
extern int padBackButtonFontChar;
extern int padAcceptButtonFontChar;
extern int cycleStart_1165 asm("cycleStart.1165");
extern char localSlotFileName_1166[] asm("localSlotFileName.1166");
extern struct pad netLocalPad[];
extern AlignedDirEntry sortedDir[];
extern AlignedDirEntry quickLoadStamp;
extern AlignedDirEntry MCA_DirContents[];
extern char ramSlot[];
extern char levelName[];
extern unsigned short hudFooterUni[];

extern "C" char *strcpy(char *, const char *);
unsigned short *textGetString(char *name);
int runConfigure(int mode, unsigned short *title, int arg);
int runBrowser(unsigned short *title);
void newMode(int a, int b);
void popPause(int a);
void startProgress(void);
void drawProgress(void);
void prepareBrowserUndo(void);
void undoBrowser(void);
int MCA_Busy(void);
void MCA_Cmd(int a, ptrint b, int c, ptrint d);
void resetWithClose(void);
void gameGetFullLevelName(char *buf);
void getBestSlotName(char *buf);
void modifyRamSlotForNetSave(void);
void unModifyRamSlotForNetSave(void);
void updateRamSlot(int a, int b);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void memcardTitle(unsigned short *buf);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);
void msgHudSetPlayerBusy(char pad, char busy);
int DLG_Active(void);

static inline int readCount()
{
    int count;
#ifdef FAYDARK_PC
    count = 0;                  // PC64: the processor's cycle counter; cycleStart is never read
#else
    __asm__ volatile("mfc0 %0,$9" : "=r"(count));
#endif
    return count;
}

// The slot is known: shows the progress screen and starts the writing.
static inline void startSaving()
{
    MC_SavingOrLoading = ranBrowser = 1;
    flareDelta_00486CB4 = 8;
    syncState = 0;
    startProgress();
}

// Exact with `mfc0 v0,$9` at 0x2515f0, stored into cycleStart (as in gameLoop).
void asyncSaveGame(void)
{
    unsigned short title[0x100];
    char name[0x100];

again:
    if (ranConfig == 0) {
        int r = runConfigure(0, textGetString("menu_savegame"), 0);
        if (r == -1) {
            ranConfig = 1;
            goto cancel;
        }
        if (r != 1)
            return;
        ranConfig = r;
    }
    if (ranBrowser == 0) {
        if (configFormatted) {
            startSaving();
        } else {
            switch (runBrowser(textGetString("MemcardSave"))) {
            case 1:
                startSaving();
                break;
            case 0:
                return;
            case -1:
                goto cancel;
            case -2:
                ranConfig = 0;
                goto again;
            }
        }
    }
    flareAlpha_00486CB0 += flareDelta_00486CB4;
    if (flareAlpha_00486CB0 >= 0x80)
        flareAlpha_00486CB0 = 0x7F;
    else if (flareAlpha_00486CB0 < 0)
        flareAlpha_00486CB0 = 0;
    if (syncState != 9 && syncState != 4)
        drawProgress();
    if (MCA_Busy() != 0)
        return;
    if (errorCondition != 0 && syncState != 9) {
        resetWithClose();
        syncState = 9;
    }
    switch (syncState) {
    case 0:
        MC_KickProtect = 1;
        gameGetFullLevelName(name);
        cycleStart_1165 = readCount();
        prepareBrowserUndo();
        if (configFormatted != 0 || browserSlot == sortedDirCount)
            getBestSlotName(localSlotFileName_1166);
        else
            strcpy(localSlotFileName_1166, sortedDir[browserSlot].name);
        syncState++;
        break;
    case 1:
        if (netNetworkMode != 0)
            modifyRamSlotForNetSave();
        else
            updateRamSlot(whichPad, 0);
        syncState++;
        break;
    case 2:
        MCA_Cmd(0, (ptrint)localSlotFileName_1166, 0x202, 0);
        MCA_Cmd(5, (ptrint)ramSlot, 0xB29C8, 0);
        MCA_Cmd(1, 0, 0, 0);
        MCA_Cmd(6, (ptrint)localSlotFileName_1166, 0, 0);
        syncState++;
        break;
    case 3:
        if (flareDelta_00486CB4 > 0) {
            quickLoadStamp = MCA_DirContents[0];
            if (netNetworkMode != 0)
                unModifyRamSlotForNetSave();
            MC_LastModeSuccessful = 1;
            flareDelta_00486CB4 = -0x10;
            MC_KickProtect = 0;
            if (netNetworkMode != 0 && levelName[0] != 0)
                flareAlpha_00486CB0 = 0;
        } else if (flareAlpha_00486CB0 == 0) {
            flareDelta_00486CB4 = 8;
            syncState++;
        }
        break;
    case 4:
        usprintf(hudFooterUni, textGetString("MemcardContinue"), (float)padAcceptButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        hudShowMsg(textGetString("MemcardSaveComplete"), textGetString("MemcardSaveGood"), hudFooterUni, flareAlpha_00486CB0, 0, 0);
        if ((netNetworkMode == 0 || levelName[0] == 0) && cutMode == 0 && DLG_Active() == 0) {
            if (flareDelta_00486CB4 > 0) {
                if (netLocalPad[whichPad].pressed & padAcceptButton)
                    flareDelta_00486CB4 = -0x10;
                break;
            }
            if (flareAlpha_00486CB0 != 0)
                break;
        }
        if (netNetworkMode == 0)
            popPause(0);
        newMode(-1, 0);
        MC_SavingOrLoading = 0;
        actionCoolOff = 0xF;
        gameControlPaused = 0xF;
        msgHudSetPlayerBusy(whichPad, 0);
        break;
    case 9:
        usprintf(hudFooterUni, textGetString("MemcardBack"), (float)padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        memcardTitle(title);
        hudShowMsg(title, textGetString("MemcardCantSave"), hudFooterUni, 0x80, 0, 0);
        if ((netLocalPad[whichPad].pressed & padBackButton) || (netNetworkMode != 0 && levelName[0] != 0)) {
            msgHudSetPlayerBusy(whichPad, 0);
            actionCoolOff = 0xF;
            MC_KickProtect = 0;
            undoBrowser();
            goto cancel;
        }
        break;
    }
    return;
cancel:
    msgHudSetPlayerBusy(whichPad, 0);
    newMode(-1, 0);
    if (netNetworkMode == 0)
        popPause(0);
}
