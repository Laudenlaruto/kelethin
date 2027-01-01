// Sound / memory card / pause helpers (8-20 instructions).
#include "../ptrint.h"
extern "C" void *memset(void *p, int c, __SIZE_TYPE__ n);
extern "C" int sprintf(char *buf, const char *fmt, ...);
extern "C" int sceMcSync(int mode, int *cmd, int *result);

struct SeqEntry {
    void *current;
    char pad004[4];
    void *slot[2];              // 0x08
    char pad010[0x18];
    void *owner;                // 0x28
    char pad02C[0x3B - 0x2C];
    char unpausable;            // 0x3B
    char pad03C[0x44 - 0x3C];
    float atten0;               // 0x44
    float atten1;               // 0x48
};

extern SeqEntry sequence[];
extern float musicDuckAmount;
extern float soundMusicVolume;
extern char vatname[] asm("vatname.844");
extern char engineCurrentLevelName[];
extern char MC_KickProtect;
extern int ranConfig;
extern int ranBrowser;
extern int MCA_FileOpen;
extern int errorCondition;
extern int checkResults;
extern char playerSelectInfo[];
extern int curPlayer;
extern int namePos;
extern char netNetworkMode;
extern char pauseStack[5];
extern char pauseStackPos;
extern int gamePause;
extern int frontEndRunning;
extern char particlesPaused;

int soundGetStreamPlayStatus(int stream);
void soundSetStreamVolume(int stream, float vol);
void newMode(int mode, int keep);
int MCA_Busy();
void resetWithClose();
void MCA_Reset();
int MCA_Cmd(int a, ptrint b, int c, ptrint d);
int MCA_Process(int *p);
int commandQueueEmpty();

void soundUpdateMusicVolume()
{
    if (soundGetStreamPlayStatus(0) & 0x20)
        soundSetStreamVolume(0, musicDuckAmount * soundMusicVolume * 0.46875f);
}

char *soundGetDialogFilename()
{
    sprintf(vatname, "%s.vat", engineCurrentLevelName);
    return vatname;
}

void soundMakeSequenceUnpausable(int id)
{
    if (id != -1 && (id & 0x8000)) {
        id &= 0xFF;
        sequence[id].unpausable = 1;
    }
}

// The distances at which the sounds of a sequence start to fade and are gone.
void soundSetSequenceAttenuation(int id, float a, float b)
{
    if (id != -1) {
        id &= 0xFF;
        sequence[id].atten0 = a;
        sequence[id].atten1 = b;
    }
}

void MC_Kick()
{
    if (!MC_KickProtect) {
        ranConfig = 0;
        ranBrowser = 0;
        newMode(-1, 0);
        if (MCA_Busy())
            resetWithClose();
    }
}

int MCA_Sync(int *p);

void resetWithClose()
{
    MCA_Reset();
    if (MCA_FileOpen) {
        MCA_Cmd(1, 0, 0, 0);
        MCA_Sync(&errorCondition);
    }
}

int MCA_Busy()
{
    if (checkResults == 1)
        return 1;
    if (sceMcSync(1, 0, 0) == 0)
        return 1;
    return commandQueueEmpty() == 0;
}

int MCA_Sync(int *p)
{
    int r;
    do {
        r = MCA_Process(p);
        if (*p)
            return 1;
    } while (r != 0);
    return 0;
}

void resetName()
{
    namePos = 0;
    memset(playerSelectInfo + curPlayer * 41, 0, 0x20);
}

void pushPause()
{
    if (!netNetworkMode) {
        pauseStack[pauseStackPos] = gamePause;
        pauseStackPos++;
        if (!frontEndRunning) {
            particlesPaused = 1;
            gamePause = 1;
        }
    }
}
