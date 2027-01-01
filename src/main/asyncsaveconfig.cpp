// asyncSaveConfig (unit main/convertPointersToIndicies): the memory card state machine that writes the game configuration
// after the configure screen (asyncMode 4); the silent variant skips the screen.
#include "../ptrint.h"
extern int ranConfig;
extern int syncState;
extern int errorCondition;
extern int MCA_Result;
extern int asyncMode;
extern int oldAsyncMode;
extern int gamePause;
extern int gameControlPaused;
extern int frontEndRunning;
extern int actionCoolOff;
extern int padBackButton;
extern int padBackButtonFontChar;
extern int delayCount;
extern int netLocalPad[];
extern signed char netNetworkMode;
extern char pauseStackPos;
extern char pauseStack[5];
extern char particlesPaused;
extern char MC_KickProtect;
extern char levelName[];
extern char configFileName[];
extern char MC_GameConfig[];
extern unsigned short hudFooterUni[];
extern unsigned short hudHeaderUni[];

unsigned short *textGetString(char *name);
int runConfigure(int mode, unsigned short *title, int arg);
int MCA_Busy(void);
void MCA_Cmd(int a, ptrint b, int c, ptrint d);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void memcardTitle(unsigned short *buf);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);

// These two are also functions of their own; the compiler put copies of them here.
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
            gameControlPaused = 0x3C;
    }
}

void asyncSaveConfig(void)
{
    unsigned short buf[0x100];

    if (ranConfig == 0) {
        int r = runConfigure(0, textGetString("MemcardSaveConfigPost"), 0);
        if (r == -1) {
            ranConfig = 1;
            goto cancel;
        }
        if (r != 1)
            return;
        ranConfig = r;
    }
    delayCount--;
    if (frontEndRunning)
        delayCount--;
    if (!MCA_Busy() && delayCount <= 0) {
        switch (syncState) {
        case 0:
            MC_KickProtect = 1;
            MCA_Cmd(0, (ptrint)configFileName, 2, 0);
            MCA_Cmd(5, (ptrint)MC_GameConfig, 0xFC, 0);
            MCA_Cmd(1, 0, 0, 0);
            delayCount = 180;
            syncState++;
            break;
        case 1:
            if (errorCondition || MCA_Result < 0) {
                syncState = 9;
            } else {
                newMode(-1, 0);
                popPause(0);
                MC_KickProtect = 0;
            }
            break;
        case 9:
            usprintf(hudFooterUni, textGetString("MemcardBack"), (float)padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
            memcardTitle(buf);
            hudShowMsg(buf, textGetString("MemcardCantSaveConfig"), hudFooterUni, 0x80, 0, 0);
            if ((netLocalPad[3] & padBackButton) || (netNetworkMode && levelName[0])) {
                actionCoolOff = 0xF;
                MC_KickProtect = 0;
                newMode(-1, 0);
                popPause(0);
            }
            break;
        }
    }
    if (syncState != 9) {
        memcardTitle(hudHeaderUni);
        hudShowMsg(hudHeaderUni, textGetString("MemcardSaveConfig1"), 0, 0x80, 0, 0);
    }
    return;
cancel:
    newMode(-1, 0);
    popPause(0);
}
