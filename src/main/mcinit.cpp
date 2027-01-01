// MC_Init (unit main/convertPointersToIndicies): sets up the memory card layer: the state variables, the save slot footprints
// (the largest level of any act), the save icon header and the two card tasks, then probes the card in port 0.
struct IconSys {                // icon.sys of a save (libmc's sceMcIconSys)
    unsigned char head[4];      // 0x000: "PS2D"
    unsigned short reserved1;
    unsigned short offsLF;      // 0x006: where the title's second line starts
    unsigned int reserved2;
    unsigned int transRate;     // 0x00C
    int bgColor[4][4];          // 0x010
    float lightDir[3][4];       // 0x050
    float lightColor[3][4];     // 0x080
    float ambient[4];           // 0x0B0
    unsigned short title[0x22]; // 0x0C0
    char fnameView[0x40];       // 0x104
    char fnameCopy[0x40];       // 0x144
    char fnameDel[0x40];        // 0x184
    unsigned char reserved3[0x200];
};
#include "../ptrint.h"
#include "saveslot.h"
extern int actLevelCount[];
extern ActLevel *allActs[];
extern int actCount;
extern int curAct;
extern int disableMC;
extern int flareAlpha_00486CB0;
extern int flareDelta_00486CB4;
extern char frontEndWasRunning;
extern int asyncMode;
extern int oldAsyncMode;
extern int configState;
extern int lastCardPort;
extern int lastCardSlot;
extern signed char pauseStackPos;
extern char keepPlayerPositions;
extern char MC_SavingOrLoading;
extern int browserState;
extern char MC_LastModeSuccessful;
extern int saveCheckPointCount;
extern char killPlayer;
extern char MC_KickProtect;
extern int MC_CheckPointAge;
extern char markFileName[];
extern char configFileName[];
extern int _3map$autoMapBitsSize;
extern int slotFootPrint;
extern int bareSlotFootPrint;
extern int slotClusters;
extern int totalClusters;
extern int totalFootPrint;
extern IconSys iconHeader;
extern char MC_Debug;
extern int MCA_Port;
extern int MCA_Slot;
extern int MCA_LastDirCount;
extern int errorCondition;
extern char MCA_Present[];
extern char MCA_Formatted[];

extern "C" int sceMcInit(void);
extern "C" int sprintf(char *, const char *, ...);
extern "C" char *strcpy(char *, const char *);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
void MCA_Init(void);
int MCA_Sync(int *p);
void MCA_Cmd(int a, ptrint b, int c, ptrint d);
void gameSetDefaultGameConfig(int which);
void MC_NewGame(int a);
void AsciiString2Sjis(unsigned char *s, unsigned short *d);
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void mcHeartBeatRun(void);
void mcHeartBeat(void);

// Raises a size to n when it is smaller.
static inline void growTo(int &most, int n)
{
    if (most < n)
        most = n;
}
void MC_Init(int disable)
{
    char name[0x100];
    int i, j, n, maxSize;

    MCA_Init();
    disableMC = disable;
    gameSetDefaultGameConfig(-1);
    if (disableMC == 0 && sceMcInit() != 0) {
        disableMC = 1;
        return;
    }
    flareAlpha_00486CB0 = 0x80;
    maxSize = 0;
    frontEndWasRunning = lastCardSlot = lastCardPort = configState = oldAsyncMode = asyncMode = curAct = -1;
    pauseStackPos = 0;
    keepPlayerPositions = 0;
    MC_SavingOrLoading = 0;
    browserState = 0;
    MC_LastModeSuccessful = 0;
    saveCheckPointCount = 0;
    flareDelta_00486CB4 = 0;
    killPlayer = 0;
    MC_KickProtect = 0;
    MC_CheckPointAge = 0;
    MC_NewGame(1);
    sprintf(markFileName, "%s", "BASLUS-20565");
    sprintf(configFileName, "%s_config", "BASLUS-20565");
    slotFootPrint = 0;
    for (i = 0; i < actCount; i++) {
        int sum = 0;
        for (j = 0; j < actLevelCount[i]; j++) {
            n = allActs[i][j].size;
            allActs[i][j].size = (n + _3map$autoMapBitsSize + 1000) & ~0x7F;
            if (maxSize < allActs[i][j].size) {
                maxSize = allActs[i][j].size;
                strcpy(name, allActs[i][j].name);
            }
            sum += allActs[i][j].size;
        }
        growTo(slotFootPrint, sum);
    }
    bareSlotFootPrint = slotFootPrint + 0x288;
    slotFootPrint = 0xB29C8;
    slotClusters = 0x2CB;
    totalClusters = 0x351;
    totalFootPrint = 0xB6F5C;
    memset(&iconHeader, 0, sizeof(iconHeader));
    iconHeader.head[0] = 'P';
    iconHeader.head[1] = 'S';
    iconHeader.head[2] = '2';
    iconHeader.head[3] = 'D';
    iconHeader.offsLF = 0x1A;
    iconHeader.lightColor[0][0] = 1.0f;
    iconHeader.lightColor[0][1] = 0.96f;
    iconHeader.lightColor[0][2] = 0.92f;
    iconHeader.lightColor[0][3] = 1.0f;
    iconHeader.lightDir[0][0] = 0.15f;
    iconHeader.lightDir[0][1] = 0.5f;
    iconHeader.lightDir[0][2] = -0.5f;
    iconHeader.lightDir[0][3] = 1.0f;
    iconHeader.ambient[0] = 0.62f;
    iconHeader.ambient[1] = 0.63f;
    iconHeader.ambient[2] = 0.71f;
    iconHeader.ambient[3] = 1.0f;
    AsciiString2Sjis((unsigned char *)"Champions Of Norrath", iconHeader.title);
    strcpy(iconHeader.fnameView, "icon.ico");
    strcpy(iconHeader.fnameCopy, "icon.ico");
    strcpy(iconHeader.fnameDel, "icon.ico");
    engineAddTask(mcHeartBeatRun, 0x14, "Async Load/Save Daemon RUN", 0);
    engineAddTask(mcHeartBeat, 0x14, "Async Load/Save Daemon DRAW", 1);
    MC_Debug = 0;
    MCA_Port = 0;
    MCA_Slot = 0;
    MCA_Cmd(8, 0, 0, 0);
    MCA_Sync(&errorCondition);
    if (MCA_Present && MCA_Formatted) {
        MCA_Cmd(6, (ptrint)"debug.sht", 0, 0);
        MCA_Sync(&errorCondition);
        n = MCA_LastDirCount;
        if (n != 0)
            MC_Debug = 1;
    }
    MCA_Slot = MCA_Port = -1;
}
