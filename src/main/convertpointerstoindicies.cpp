// main/convertPointersToIndicies (the memory card code)
#include "../ptrint.h"
#include "net.h"
#include "netlobby.h"
#include "mcconfig.h"
#include "saveslot.h"
#include "sdk.h"
#include "map.h"

extern char ramSlot[0xB29C8];       // the saved game being built in RAM: header, then camera/jump gate parts, then players
int jumpGateSaveFootPrint(void);
void convertPointersToIndicies(int);

extern sceMcTblGetDir MCA_DirContents[];

// Whether directory entry a is at least as recent as b (compares year, month, day, then hour/min/sec as one number).
int moreRecent(int a, int b)
{
    sceMcTblGetDir *x = &MCA_DirContents[a];
    sceMcTblGetDir *y = &MCA_DirContents[b];
    unsigned int ka, kb;
    if (x->modify.year < y->modify.year)
        return 0;
    if (y->modify.year < x->modify.year)
        return 1;
    if (x->modify.month < y->modify.month)
        return 0;
    if (y->modify.month < x->modify.month)
        return 1;
    if (x->modify.day < y->modify.day)
        return 0;
    if (y->modify.day < x->modify.day)
        return 1;
    ka = (x->modify.hour << 16) | (x->modify.min << 8) | x->modify.sec;
    kb = (y->modify.hour << 16) | (y->modify.min << 8) | y->modify.sec;
    if (ka < kb)
        return 0;
    return 1;
}

extern int asyncMode;
extern int disableMC;
extern int ranConfig;
extern int delayCount;
extern int saveCheckPointCount;
extern unsigned char saveConfigEndGame;
extern int gameBailFromGameLoop;
void newMode(int mode, int keep);
void pushPause(void);
int engineTaskActive(char *name);
extern "C" int strcmp(const char *, const char *);

// Asks for the game configuration to be saved in the background: flags is or-ed into the configuration's first word; with the
// memory card disabled this only asks the game to bail out of its loop (when endGame is set).
void MC_SaveConfigSilent(int flags, int endGame)
{
    int *p = (int *)&MC_GameConfig;
    *p |= flags;
    if (disableMC != 0) {
        if (endGame != 0)
            gameBailFromGameLoop = 0x65;
    } else {
        saveConfigEndGame = endGame;
        ranConfig = 0;
        delayCount = 0;
        pushPause();
        newMode(5, 0);
    }
}

// Restarts the auto check point save countdown (10 when level is the saved one, else 1), unless the card is busy.
void MC_ResetAutoCheckPointSave(char *level)
{
    if (asyncMode != 7 && asyncMode != 3) {
        if (engineTaskActive("deathTask") == 0) {
            if (strcmp(level, "arena1") == 0)
                saveCheckPointCount = 10;
            else
                saveCheckPointCount = 1;
        }
    }
}

extern PlayerGold tempPlayerStruct[];
void convertIndiciesToPointers(int);

// Makes the temporary player i (as unpacked from a save) the real one.
void MC_ConvertTempPlayerToReal(int i)
{
    player[i] = tempPlayerStruct[i];
    convertIndiciesToPointers(i);
}

void gameGetFullLevelName(char *buf);

// Whether the level being played is already in the table of saved levels.
int MC_HasThisLevelBeenSaved(void)
{
    char buf[0x100];
    SavedLevel *p = (SavedLevel *)&ramSlot[0x1B610];
    int i;
    gameGetFullLevelName(buf);
    for (i = 0; i < 26 && p[i].name[0] != 0; i++) {
        if (strcmp(p[i].name, buf) == 0)
            return 1;
    }
    return 0;
}

extern char pauseStack[5];
extern char pauseStackPos;
extern int gamePause;
extern int gameControlPaused;
extern int frontEndRunning;
extern char particlesPaused;
extern char netNetworkMode;
int MCA_Cmd(int a, ptrint b, int c, ptrint d);
extern "C" char *strcpy(char *, const char *);
extern "C" __SIZE_TYPE__ strlen(const char *);
unsigned short *textGetString(char *name);

extern int MCA_FileOpen;
extern int syncState;
extern int errorCondition;
void MCA_Reset(void);
int MCA_Sync(int *p);

// Abandons the card query that is running: resets the card (closing the open file) and forgets its error and sync state.
void stopCardQuery(void)
{
    MCA_Reset();
    if (MCA_FileOpen != 0) {
        MCA_Cmd(1, 0, 0, 0);
        MCA_Sync(&errorCondition);
    }
    errorCondition = 0;
    if (asyncMode == -1)
        syncState = 0;
}

extern int actLevelCount[];     // the number of levels in each act
extern ActLevel *allActs[];
extern int actCount;
extern int curAct;
extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);

// The act whose level list holds the level name, or -1.
int MC_NameToAct(char *name)
{
    int i, j;
    for (i = 0; i < actCount; i++) {
        for (j = 0; j < actLevelCount[i]; j++) {
            if (strncmp(allActs[i][j].name, name, strlen(allActs[i][j].name)) == 0)
                goto done;
        }
    }
done:
    return i != actCount ? i : -1;
}

// The size class of the level called name, or -1.
int MC_NameToSize(char *name)
{
    int i, j;
    for (i = 0; i < actCount; i++) {
        for (j = 0; j < actLevelCount[i]; j++) {
            if (strcmp(allActs[i][j].name, name) == 0)
                return allActs[i][j].size;
        }
    }
    return -1;
}

// Whether the level name is one of the current act's (MC_NameToAct, inlined).
int MC_IsLevelInCurAct(char *name)
{
    int i, j, act;
    for (i = 0; i < actCount; i++) {
        for (j = 0; j < actLevelCount[i]; j++) {
            char *s = allActs[i][j].name;
            if (strncmp(allActs[i][j].name, name, strlen(s)) == 0)
                goto done;
        }
    }
done:
    act = (i != actCount) ? i : -1;
    return act == curAct;
}

extern float progress;
extern int shopRunning;
extern char interfaceOn;
extern int curPlaySeconds;
extern int MC_CheckPointAge;
extern int gameRecallInhibit;
extern int gameNoDraw;
extern char engineCurrentLevelName[];
extern "C" void scePrintf(const char *fmt, ...);
extern "C" char *strstr(const char *, const char *);
void MC_SaveCheckPoint(int a, int b, int c);

// Whether the game camera is following the players.
static inline bool cameraFollows() { return gameCam->mode == 1; }

// Once a frame: advances the save progress timer and the play clock, and counts the auto check point countdown down.
void mcHeartBeatRun(void)
{
    static int localFrameCount;
    if (progress < 402.0f) {
        if (asyncMode == 3)
            progress = progress + 1.333333254f;
        else
            progress = progress + 0.8333332539f;
    } else {
        progress = 402.0f;
    }
    if (gamePause == 0 || shopRunning != 0 || interfaceOn != 0) {
        if (++localFrameCount >= 0x3D) {
            localFrameCount = 0;
            curPlaySeconds++;
        }
    }
    MC_CheckPointAge++;
    if (disableMC != 0 && asyncMode != 0 && asyncMode != 7)
        return;
    if (asyncMode != -1 || saveCheckPointCount <= 0 || frontEndRunning != 0)
        return;
    if (gameRecallInhibit != 0 && strcmp(engineCurrentLevelName, "arena1") != 0)
        return;
    if (gameNoDraw != 0 || !cameraFollows())
        return;
    if (strstr(engineCurrentLevelName, "kelsel") != 0 || gamePause != 0)
        return;
    if (saveCheckPointCount == 0x63) {
        saveCheckPointCount = 0;
    } else if (--saveCheckPointCount == 0) {
        scePrintf("mcHeartBeat RUN\n");
        MC_SaveCheckPoint(0, 1, 0);
    }
}
extern int gameNetReplicateQuestItems;

// What of a saved player (PlayerGold) the players of a network game share.
struct SavedPlayer {
    char pad0000[0x24];
    char savedLevel[0x20];      // 0x24
    float savedPos[3];          // 0x44
    char pad0050[0x4568 - 0x50];
    char quests[0x1004];        // 0x4568: the quest log and how many are in it
};

// Copies the first player's saved important things (a 2 byte and a 12 byte header, the name, the 12 bytes at 0x44 and the 0x1004
// at 0x4568) into every other player's slot of the RAM save; the headers go through a stack buffer.
void MC_ReplicateFirstPlayersImportantThings(void)
{
    signed char *p = (signed char *)ramSlot + 0x70;
    signed char *first = 0;
    struct Hdr2 {
        signed char a, b;
    } b2;
    struct __attribute__((packed)) Hdr12 {
        unsigned long long a;
        unsigned int b;
    } b12;
    p = gameCam->GetSaveFootPrint() + p;
    p += jumpGateSaveFootPrint();
    p += 0x1008;
    for (int i = 0; i < 4; i++) {
        if (i == 0)
            b2 = *(Hdr2 *)p;
        else
            *(Hdr2 *)p = b2;
        p += 2;
        if (i == 0)
            b12 = *(Hdr12 *)p;
        else
            *(Hdr12 *)p = b12;
        p += 0xC;
        if (i == 0) {
            first = p;
        } else {
            SavedPlayer *to = (SavedPlayer *)p;
            SavedPlayer *from = (SavedPlayer *)first;
            strcpy(to->savedLevel, from->savedLevel);
            MC_ByteCopy(to->savedPos, from->savedPos, sizeof(from->savedPos));
            MC_ByteCopy(to->quests, from->quests, sizeof(from->quests));
        }
        p += 0x5DB0;
    }
    gameNetReplicateQuestItems = 1;
}

void MC_SetNewAct(int act);

// Switches to the act that holds the level (MC_NameToAct, inlined); 1 when the act changed.
int MC_SetActByLevelName(char *name)
{
    int i, j, act;
    for (i = 0; i < actCount; i++) {
        for (j = 0; j < actLevelCount[i]; j++) {
            if (strncmp(allActs[i][j].name, name, strlen(allActs[i][j].name)) == 0)
                goto done;
        }
    }
done:
    act = (i != actCount) ? i : -1;
    if (act == -1)
        return 0;
    if (curAct != act) {
        MC_SetNewAct(act);
        return 1;
    }
    return 0;
}

struct McStampTime {
    unsigned long long a:8;
    unsigned long long b:16;
    unsigned long long c:8;
    unsigned long long d:16;
    unsigned short e;
};
struct McEntryTime {
    unsigned int a:8;
    unsigned int b:16;
    unsigned int c:8;
    unsigned int d:16;
    unsigned short e;
};
struct QuickLoadStamp {         // the entry of the save that the quick load loads
    McStampTime time;
    char pad10[0x20 - sizeof(McStampTime)];
    char name[0x20];            // 0x20
};
extern QuickLoadStamp quickLoadStamp;

// Whether the card's directory entry is the one the quick load stamp was made for (same name and creation time).
int dirEntryIsQuickLoad(sceMcTblGetDir *dir)
{
    int r = strcmp(dir->name, quickLoadStamp.name);
    McStampTime *k = &quickLoadStamp.time;
    McEntryTime *e = (McEntryTime *)dir;
    if (r == 0) {
        if (e->b == (int)k->b) {
            if (e->c == k->c) {
                if (e->d == (int)k->d) {
                    if (e->e == k->e)
                        return 1;
                }
            }
        }
    }
    return 0;
}

extern unsigned int eRandState;

// The name of a random level of the current act.
char *MC_GetRandomLevelInAct(void)
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return allActs[curAct][(int)(eRandState >> 16) % actLevelCount[curAct]].name;
}

// Reads the RAM slot's save for the network game list: the name of its level (copied into name), its byte at 0x6C (a2) and a
// byte of the first player (a1).
void MC_GetNetGameInfo(int *a1, int *a2, char *name)
{
    char *base = ramSlot;
    char *p;
    int i;
    unsigned short *s;
    int n;
    p = base + 0x70;
    p = p + gameCam->GetSaveFootPrint();
    p = p + jumpGateSaveFootPrint();
    p = p + 0x1008;
    i = 0;
    for (;;) {   // MC_GetRamPlayerPtr(0), inlined
        p += 0xE;
        if (i == 0)
            break;
        i++;
        if (i < 4) {
            p += 0x5DB0;
            continue;
        }
        p = 0;
        break;
    }
    s = textGetString(base);
    n = 0;
    while (s[n] != 0) {
        name[n] = s[n];
        n++;
    }
    name[n] = s[n];
    *a2 = base[0x6C];
    *a1 = p[0x58];
}

extern "C" void *memcpy(void *dst, const void *src, __SIZE_TYPE__ n);
extern char undoQuickLoadStamp[0x40];

// Keeps the quick load stamp so the browser can undo a change of it.
void prepareBrowserUndo(void)
{
    memcpy(undoQuickLoadStamp, &quickLoadStamp, 0x40);
}

// Puts the quick load stamp back as prepareBrowserUndo kept it.
void undoBrowser(void)
{
    memcpy(&quickLoadStamp, undoQuickLoadStamp, 0x40);
}

// Sends the card the command sequence that resets the named file.
void resetFile(char *name)
{
    MCA_Cmd(0, (ptrint)name, 2, 0);
    MCA_Cmd(2, 0x1B610, 0, 0);
    MCA_Cmd(5, 0, 0x288, 0);
    MCA_Cmd(1, 0, 0, 0);
}

// Pops the pause stack (dropping the pop's own level when clear is set) and applies the level that is left, except in a
// network game.
void popPause(int clear)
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

// The text of a level's long name: tries the name with its last characters cut off until a text of type 0x3A is found.
unsigned short *getLongLevelName(char *path)
{
    char buf[0x80];
    unsigned short *n = 0;
    strcpy(buf, path);
    while (strlen(buf) >= 2) {
        n = textGetString(buf);
        if (n[2] != 0x3A)
            break;
        buf[strlen(buf) - 1] = 0;
    }
    if (n == 0)
        return textGetString(path);
    return n;
}

// Starts player p from its packed entry (41 bytes each: name, class, look bytes) and converts the pointers of the save.
void MC_BuildPackedPlayer(playerEntry *e, int p)
{
    char *q = (char *)(p * 0x29 + (ptrint)e);
    playerInit(p, q[0x20], q, q[0x21], q[0x22], q[0x24], q[0x23], q + 0x25);
    convertPointersToIndicies(p);
}

// Sets the number of players the RAM slot holds (in its header and again in the player table after the camera's and
// jump gates' parts of the save).
void MC_SetRamNmPlayers(int n)
{
    char *p = ramSlot;
    *(unsigned short *)(p + 0x6A) = n;
    p += 0x70;
    p = gameCam->GetSaveFootPrint() + p;
    p += jumpGateSaveFootPrint();
    p += 0x1004;
    MC_ByteCopy(p, &n, 4);
    p += 4;
}

// The RAM slot's saved player i (of 4), or 0 when i is out of range.
PlayerGold *MC_GetRamPlayerPtr(int i)
{
    char *p = ramSlot + 0x70;
    p = gameCam->GetSaveFootPrint() + p;
    p += jumpGateSaveFootPrint();
    p += 0x1008;
    for (int k = 0; k < 4; k++) {
        p += 0xE;
        if (k == i)
            return (PlayerGold *)p;
        p += 0x5DB0;
    }
    return 0;
}

extern char whichPad;
int runConfigure(int a, unsigned short *text, int b);

// Opens the configuration screen with its title text; anything but a result of 0 or 2 leaves the game's loop.
void asyncConfigure(void)
{
    unsigned short buf[0x80];
    usprintf(buf, textGetString("ConfigTitle"), 137.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    whichPad = 0;
    int r = runConfigure(1, buf, 0);
    if (r != 0 && r != 2) {
        newMode(-1, 0);
        gameBailFromGameLoop = 1;
    }
}

extern int actionCoolOff;
extern char fullLaunchOK;
extern char frontEndWasRunning;
extern int ranBrowser;
extern int flareDelta_00486CB4;
extern int flareAlpha_00486CB0;
extern char MC_SavingOrLoading;
extern char MC_LastModeSuccessful;
extern char MC_FrontEndImport;
extern unsigned short *pcTitle;
extern char pcNmPlayers;
extern char pcLaunch;

// Starts the load game browser for a pad; ignored while the cards are disabled or an action is cooling off.
void MC_LoadGameBrowser(int pad, int fullLaunch)
{
    if (disableMC == 0 && actionCoolOff == 0) {
        whichPad = pad;
        pushPause();
        frontEndWasRunning = *(unsigned char *)&frontEndRunning;    // the flag is a byte here, a word elsewhere
        fullLaunchOK = fullLaunch;
        ranConfig = 0;
        ranBrowser = 0;
        flareDelta_00486CB4 = 0;
        flareAlpha_00486CB0 = 0;
        MC_SavingOrLoading = 0;
        MC_LastModeSuccessful = 0;
        newMode(3, 0);
    }
}

// Opens the player picker, unless the cards are disabled or busy (an async job running, or an error pending).
void MC_ChangePlayers(int pad, unsigned short *title, int nmPlayers, int launch, int frontEndImport)
{
    int busy = 0;
    if (disableMC == 0) {
        busy = 1;
        if (asyncMode == -1)
            busy = errorCondition != 0;
    }
    if (!busy) {
        whichPad = pad;
        MC_FrontEndImport = frontEndImport;
        pcTitle = title;
        pcNmPlayers = nmPlayers;
        pcLaunch = launch;
        MC_LastModeSuccessful = 0;
        stopCardQuery();
        newMode(7, 0);
        pushPause();
    }
}

extern sceMcTblGetDir sortedDir[];
extern int sortedDirCount;
extern "C" int sscanf(const char *s, const char *fmt, ...);

// Writes the name of the first "slot%d" number (up to 63) that no save in the directory uses.
void getBestSlotName(char *out)
{
    int n, i;
    int found;
    char tmp[0x100];
    char *names = sortedDir[0].name + 1;
    for (n = 0; n < 0x40; n++) {
        for (i = 0; i < sortedDirCount; i++) {
            strcpy(tmp, names + i * 0x40 + 0xC);
            sscanf(tmp, "slot%d", &found);
            if (found == n)
                break;
        }
        if (i == sortedDirCount)
            break;
    }
    sprintf(out, "%s_slot%d", "BASLUS-20565", n);
}

void MCA_Process(int *error);
void asyncSaveGame(void);
void asyncLoadGame(void);
void asyncSaveConfig(void);
void asyncSaveConfigSilent(void);
void asyncChangePlayers(void);
void netBlankController(int pad, int flag);

// Called every frame: runs the memory card queue, then the job selected by asyncMode (0 configure, 2 save, 3 load,
// 4/5 save the config, 7 change players), and counts down the cool-off after an action.
void mcHeartBeat(void)
{
    if (disableMC != 0 && asyncMode != 0 && asyncMode != 7)
        return;
    MCA_Process(&errorCondition);
    switch (asyncMode) {
    case 2:
        asyncSaveGame();
        netBlankController(whichPad, 1);
        break;
    case 3:
        asyncLoadGame();
        break;
    case 4:
        asyncSaveConfig();
        break;
    case 5:
        asyncSaveConfigSilent();
        break;
    case 0:
        asyncConfigure();
        break;
    case 7:
        asyncChangePlayers();
        break;
    }
    errorCondition = 0;
    if (actionCoolOff != 0)
        actionCoolOff--;
}

void msgHudSetPlayerBusy(char pad, char busy);

// Opens the save game browser for a pad, when some player is alive and the cards are free (and in a net game, the pad is local).
void MC_SaveGameBrowser(int pad)
{
    int anyAlive = 0;
    for (int i = 0; i < nmPlayers; i++) {
        Creature *c = player[i].creature;
        if (c && !(c->flags & 8) && player[i].hp > 0.0f)
            anyAlive = 1;
    }
    if (anyAlive && disableMC == 0 && asyncMode == -1 && actionCoolOff == 0 && (netNetworkMode == 0 || netPlayerIsLocal(pad))) {
        pushPause();
        whichPad = pad;
        ranConfig = 0;
        ranBrowser = 0;
        MC_LastModeSuccessful = 0;
        msgHudSetPlayerBusy(pad, 1);
        newMode(2, 0);
    }
}

// The index of the level called name in the header read from the card, with its offset in the file stored in *offset;
// -1 when the card cannot be read or it is not there.
int findHeaderEntryAsync(char *name, int *offset)
{
    SavedLevel table[27];
    int i, pos = 0;
    MCA_Cmd(2, 0x1B610, 0, 0);
    MCA_Cmd(3, (ptrint)table, 0x288, 0);
    if (MCA_Sync(&errorCondition))
        return -1;
    for (i = 0; i < 0x1A && table[i].name[0]; i++) {
        if (strcmp(table[i].name, name) == 0) {
            *offset = pos;
            return i;
        }
        pos += table[i].size;
    }
    return -1;
}

// The index of the level whose name starts the given name in the current act's level list, or -1.
int getSaveTableEntry(char *name)
{
    int i;
    if (curAct == -1)
        return -1;
    for (i = 0; i < actLevelCount[curAct]; i++) {
        if (strncmp(allActs[curAct][i].name, name, strlen(allActs[curAct][i].name)) == 0)
            return i;
    }
    return -1;
}

extern int bufferBytes;
int objectGetSaveData(char *buf, int size);
int floorGetSaveInfo(char *buf, int size);

// Writes the level's save data into buf: the objects (sizes first), the floor info, then the automap.
void saveLevelDataASync(char *buf, int size)
{
    int floorBytes;
    char name[0x100];
    gameGetFullLevelName(name);
    size -= map::autoMapBitsSize;
    size -= 0x18;
    bufferBytes = objectGetSaveData(buf + 8, size);
    memcpy(buf, &bufferBytes, 4);
    buf += bufferBytes;
    size -= bufferBytes;
    floorBytes = floorGetSaveInfo(buf + 0x10, size + 8);
    buf += 8;
    memcpy(buf, &floorBytes, 4);
    buf += floorBytes;
    map::writeMap((unsigned char *)buf + 8);
}

extern int levelFlags;
extern unsigned char gameOver;

static inline int readCount()
{
    int count;
#ifdef FAYDARK_PC
    count = 0;                  // PC64: the processor's cycle counter; what is read here is not used
#else
    __asm__ volatile("mfc0 %0,$9" : "=r"(count));
#endif
    return count;
}

// Exact with `mfc0 v1,$9` at 0x2507ec, whose result is not used (as in routeMakeLattice).
// Records the level in the table of saved levels (adding its size when new) and saves its data if it still fits.
int MC_SaveLevelEntities(char *name)
{
    int i, size, total;
    SaveTail *t;
    if (asyncMode == 3)
        return 0;
    readCount();
    if (levelFlags & 0x800)
        goto done;
    size = 0x88B8;
    if (!gameOver) {
        i = getSaveTableEntry(name);
        if (i == -1)
            goto done;
        size = allActs[curAct][i].size;
    }
    t = (SaveTail *)&ramSlot[0x1B610];
    total = 0;
    for (i = 0; i < 26 && t->rec[i].name[0] && strcmp(t->rec[i].name, name) != 0; i++)
        total += t->rec[i].size;
    if (!t->rec[i].name[0]) {
        strcpy(t->rec[i].name, name);
        t->rec[i].size = size;
    }
    if (0x1B898 + (total + t->rec[i].size) <= sizeof(ramSlot)) {
        saveLevelDataASync(&ramSlot[0x1B898] + total, t->rec[i].size);
        return 0;
    }
    for (i = 0; i < 26 && t->rec[i].name[0]; i++)
        ;
done:
    return 0;
}

extern int MCA_Port;
extern int MCA_Slot;
extern "C" int scePadGetSlotMax(int port);
char *getSlotName(int port, int slot, char *maxSlots);

// The memory card title: the "MemcardPS2" text with the name of the current slot.
unsigned short *memcardTitle(unsigned short *buf)
{
    unsigned short *fmt = textGetString("MemcardPS2");
    usprintf(buf, fmt, 137.0f, (float)TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    return buf;
}

// The name of a card slot ("1", or "1A" with a multitap); -1 and -1 mean the current one, anything else unknown gives "".
char *getSlotName(int port, int slot, char *maxSlots)
{
    static char name[8];
    if (port == -1 && slot == port) {
        port = MCA_Port;
        slot = MCA_Slot;
    }
    if (port != -1 && slot != -1) {
        int max = maxSlots ? maxSlots[port] : scePadGetSlotMax(port);
        if (max >= 2)
            sprintf(name, "%d-%c", port + 1, slot + 'A');
        else
            sprintf(name, "%d", port + 1);
    } else {
        strcpy(name, "");
    }
    return name;
}

extern int browserOverwrite;
extern float progress;

// The progress bar of a card load or save, with the message naming the slot underneath.
void drawProgress(void)
{
    unsigned short buf[0x200];
    rectangleDraw(0x77, 0x105, (int)progress + 0x77, 0x10F, 6, ((int)((float)flareAlpha_00486CB0 * 0.0078125f * 128.0f) << 24) | 0x276B7F);
    rectangleDraw(0x77, 0x103, 0x209, 0x111, 6, ((int)((float)flareAlpha_00486CB0 * 0.0078125f * 64.0f) << 24) | 0x141414);
    if (asyncMode == 3) {
        unsigned short *fmt = textGetString("memcardLoadGame");
        usprintf(buf, fmt, 137.0f, (float)TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 137.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    } else if (browserOverwrite != 0) {
        unsigned short *fmt = textGetString("Memcard2OverwriteMsg");
        usprintf(buf, fmt, 137.0f, (float)TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 137.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    } else {
        unsigned short *fmt = textGetString("Memcard3SaveMsg");
        usprintf(buf, fmt, 137.0f, (float)TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 137.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    hudShowMsg(0, buf, 0, flareAlpha_00486CB0, 0, 0);
}
