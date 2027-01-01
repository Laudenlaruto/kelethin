// runConfigure (unit main/convertPointersToIndicies): finds the memory card to use: probes the ports, lets the player choose between several cards,
// checks and formats the card, repairs or creates the game's directory with its icon and configuration files, and reads the configuration.
#include "../ptrint.h"
#include "mcconfig.h"
#include "pad.h"
#include "savegame.h"

struct Font;

extern sceMcTblGetDir MCA_DirContents[];
extern int MCA_Present[2][4];
extern int MCA_Formatted[2][4];
extern int MCA_LastDirCount;
extern int MCA_Port;
extern int MCA_Slot;
extern int MCA_Result;
extern int errorCondition;
extern struct pad netLocalPad[];
extern signed char whichPad;
extern signed char netNetworkMode;
extern signed char configFormatted;
extern signed char MC_Debug;
extern char slotsCorrupted[27];         // which directory entries are saves of the wrong size
extern char iconHeader[964];
extern char configFileName[];
extern char markFileName[];
extern char tempBuffer[];
extern int sessionMark;
extern int blocksFree;
extern int totalClusters;
extern int wasFormatting;
extern int configState;
extern int asyncMode;
extern int disableMC;
extern int delayCount;
extern int flareAlpha_00486CB0;
extern int flareDelta_00486CB4;
extern int frontEndRunning;
extern int lastCardPort;
extern int lastCardSlot;
extern int padAcceptButton;
extern int padAcceptButtonFontChar;
extern int padBackButton;
extern int padBackButtonFontChar;
extern unsigned short hudHeaderUni[];
extern unsigned short hudFooterUni[];
extern Font *smallFont;
// the function's own static variables
extern int oldCard asm("oldCard.1178");
extern int curCard asm("curCard.1179");
extern int cdPos asm("cdPos.1180");
extern int iconBytes asm("iconBytes.1181");
extern int fakeCardDisplay asm("fakeCardDisplay.1182");
extern float st asm("st.1183");
extern signed char cdDone asm("cdDone.1184");
extern char originalSlotCount[2] asm("originalSlotCount.1185");

extern "C" int strcmp(const char *, const char *);
extern "C" char *strstr(const char *, const char *);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern "C" int sceMtapPortOpen(int port);
extern "C" int scePadGetSlotMax(int port);
unsigned short *textGetString(char *name);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);
int hudRunYesNo(unsigned short *text, int width, int who, int x, int y);
void *lumpFindResource(char *lump, char *name);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontPrint(int x, int y, char *text, int color);
void fontEnd(void);
void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags);
float evalHermite(float t, float p0, float p1, float m0, float m1);
void cdLoadAsync(char *name, void *dest, char *result, int size, int offset);
char *getSlotName(int port, int slot, char *maxSlots);
int dirEntryIsQuickLoad(sceMcTblGetDir *e);
void resetQuickLoad(void);
void resetWithClose(void);
void pushPause(void);
void popPause(int clear);
int MCA_Busy(void);
void MCA_Cmd(int a, ptrint b, int c, ptrint d);
void MCA_Reset(void);

#define PRESSED(button) (netLocalPad[whichPad].pressed & (button))

// One frame of the search for a card. `atBoot` is set for the check when the game starts, `choose` asks the player even when the last card is
// still there. Returns 0 while it runs, 1 with a usable card in MCA_Port and MCA_Slot, -1 when the player gave up.
int runConfigure(int atBoot, unsigned short *title, int choose)
{
    unsigned short text[0x200];
    int waiting;
    int result = 0;
    int i;

    if (configState == -1) {
        pushPause();
        fakeCardDisplay = 0;
        flareDelta_00486CB4 = 8;
        flareAlpha_00486CB0 = 0;
        if (disableMC)
            configState = 30;
        else
            configState = 0;
        configFormatted = 0;
    }
    waiting = 0;
    delayCount--;
    if (frontEndRunning)
        delayCount--;
    flareAlpha_00486CB0 += flareDelta_00486CB4;
    if (flareAlpha_00486CB0 >= 0x80)
        flareAlpha_00486CB0 = 0x7F;
    else if (flareAlpha_00486CB0 < 0)
        flareAlpha_00486CB0 = 0;
    if (MCA_Port == -1 || configState < 4) {
        usprintf(hudHeaderUni, textGetString("memcardPS2Search"), 137.0f, 0, 0, 0, 0, 0, 0, 0);
    } else {
        unsigned short *fmt = textGetString("MemcardPS2");
        usprintf(hudHeaderUni, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(MCA_Port, MCA_Slot, originalSlotCount)), 0, 0, 0, 0, 0, 0);
    }

    switch (configState) {
    case 0:
        wasFormatting = 0;
        MCA_Reset();
        sceMtapPortOpen(2);
        sceMtapPortOpen(3);
        originalSlotCount[0] = scePadGetSlotMax(0);
        originalSlotCount[1] = scePadGetSlotMax(1);
        waiting = 1;
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 4; j++)
                MCA_Cmd(8, i, j, 0);
        }
        configFormatted = 0;
        configState++;
        break;
    case 1:
        waiting = 1;
        if (MCA_Busy() || delayCount > 0)
            break;
        fakeCardDisplay = 0;
        configState = 2;
        break;
    case 2: {
        waiting = 1;
        int cards = 0;
        int slot = -1;
        int port = -1;
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 4; j++) {
                if (MCA_Present[i][j]) {
                    port = i;
                    slot = j;
                    cards++;
                }
            }
        }
        if (atBoot) {
            if (cards == 0) {
                configState = 31;
            } else if (cards >= 2) {
                configState = 3;
            } else {
                MCA_Port = port;
                MCA_Slot = slot;
                if (!MCA_Formatted[MCA_Port][MCA_Slot])
                    configState = 9;
                else
                    configState = 7;
            }
            break;
        }
        if (choose && cards >= 2) {
            configState = 3;
            break;
        }
        if (lastCardPort != -1 && MCA_Present[lastCardPort][lastCardSlot] && MCA_Formatted[lastCardPort][lastCardSlot]) {
            MCA_Port = lastCardPort;
            MCA_Slot = lastCardSlot;
            configState = 7;
            break;
        }
        if (cards == 0) {
            configState = 31;
        } else if (cards >= 2) {
            configState = 3;
        } else {
            MCA_Port = port;
            MCA_Slot = slot;
            if (MCA_Formatted[MCA_Port][MCA_Slot])
                configState = 7;
            else if (asyncMode == 2 || asyncMode == 4 || asyncMode == 5)
                configState = 10;
            else
                configState = 9;
        }
        break;
    }
    case 3:
        wasFormatting = 0;
        originalSlotCount[0] = scePadGetSlotMax(0);
        waiting = 1;
        originalSlotCount[1] = scePadGetSlotMax(1);
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 4; j++)
                MCA_Cmd(8, i, j, 0);
        }
        delayCount = 60;
        st = 1.0f;
        oldCard = 0;
        curCard = 0;
        configState++;
        break;
    case 4:
        if (MCA_Busy() || delayCount > 0) {
            waiting = 1;
            break;
        }
        for (int i = 0; i < 2; i++)
            ;
        configState++;
        break;
    case 5: {
        Font *font = frontEndRunning ? (Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt") : smallFont;
        fontStart(font, 6, ((unsigned)(flareAlpha_00486CB0 * (1.0f / 128.0f) * 128.0f) << 24) | 0x323C3C, -1);
        int cards = 0;
        int slot = -1;
        int port = -1;
        int n = 0;
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 4; j++) {
                if (MCA_Present[i][j])
                    cards++;
            }
        }
        if (cards == 0) {
            configState = 31;
            break;
        }
        int top = 210 - cards / 2 * 18;
        float t = evalHermite(st, 0.0f, 1.0f, 0.0f, 0.0f);
        int from = top + oldCard * 18;
        float y = from + (top + curCard * 18 - from) * t;
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 4; j++) {
                if (MCA_Present[i][j]) {
                    fontPrint(310, top + n * 18, getSlotName(i, j, originalSlotCount), 100000);
                    if (curCard == n) {
                        port = i;
                        slot = j;
                    }
                    n++;
                }
            }
        }
        fontEnd();
        rectangleDraw(260, (int)y + 6, 380, (int)y + 24, 6, ((int)(flareAlpha_00486CB0 * (1.0f / 128.0f) * 64.0f) << 24) | 0x366876);
        usprintf(hudFooterUni, textGetString("ConfigContinueDecline"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        hudShowMsg(textGetString("Memcard2SlotSelectionTitle"), 0, hudFooterUni, flareAlpha_00486CB0, 400, 150);
        if (flareDelta_00486CB4 < 0) {
            if (flareAlpha_00486CB0 == 0)
                configState = 30;
            break;
        }
        if (st == 1.0f) {
            if (curCard && PRESSED(0x101000)) {
                oldCard = curCard;
                curCard--;
                st = 0.0f;
            }
            if (curCard < cards - 1 && PRESSED(0x204000)) {
                oldCard = curCard;
                curCard++;
                st = 0.0f;
            }
            if (PRESSED(padAcceptButton)) {
                resetQuickLoad();
                MCA_Port = port;
                MCA_Slot = slot;
                delayCount = 60;
                MCA_Cmd(8, port, slot, 0);
                configState = 6;
                break;
            }
        }
        st += 0.125f;
        if (st > 1.0f)
            st = 1.0f;
        if (PRESSED(padBackButton))
            flareDelta_00486CB4 = -16;
        break;
    }
    case 6:
        waiting = 1;
        if (MCA_Busy() || delayCount > 0)
            break;
        if (!MCA_Present[MCA_Port][MCA_Slot]) {
            resetWithClose();
            configState = 32;
            break;
        }
        if (MCA_Formatted[MCA_Port][MCA_Slot])
            configState = 7;
        else if (atBoot)
            configState = 9;
        else if (asyncMode == 2 || asyncMode == 4 || asyncMode == 5)
            configState = 10;
        else
            configState = 9;
        break;
    case 7:
        waiting = 1;
        MCA_Cmd(8, MCA_Port, MCA_Slot, (ptrint)&blocksFree);
        MCA_Cmd(10, (ptrint)"/BASLUS-20565", 0, 0);
        configState = 8;
        break;
    case 8:
        waiting = 1;
        if (MCA_Busy())
            break;
        if (MCA_Result == -4) {
            waiting = 0;
            if (blocksFree >= totalClusters && asyncMode != 3) {
                usprintf(text, textGetString("Memcard2NoConfigFiles"), totalClusters, 0, 0, 0, 0, 0, 0, 0);
                usprintf(hudFooterUni, textGetString("MemcardContinueBack"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
                hudShowMsg(hudHeaderUni, text, hudFooterUni, flareAlpha_00486CB0, 0, 0);
                if (PRESSED(padAcceptButton))
                    configState = 12;
                else if (PRESSED(padBackButton))
                    configState = 3;
            } else if (asyncMode == 3) {
                usprintf(hudFooterUni, textGetString("MemcardBack"), padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
                hudShowMsg(hudHeaderUni, textGetString("Memcard2NoSaveData"), hudFooterUni, flareAlpha_00486CB0, 0, 0);
                if (PRESSED(padBackButton))
                    configState = 30;
            } else {
                configState = 20;
            }
        } else if (MCA_Result < 0) {
            resetWithClose();
            configState = 32;
        } else {
            configState = 14;
        }
        break;
    case 9: {
        if (atBoot) {
            usprintf(hudFooterUni, textGetString("MemcardContinue"), padAcceptButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
            if (flareDelta_00486CB4 >= 0) {
                if (PRESSED(padAcceptButton))
                    flareDelta_00486CB4 = -16;
            } else if (flareAlpha_00486CB0 == 0) {
                configState = 30;
            }
        } else {
            usprintf(hudFooterUni, textGetString("ConfigTryAgainDecline"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
            if (PRESSED(padBackButton))
                configState = 30;
            else if (PRESSED(padAcceptButton))
                configState = 3;
        }
        unsigned short *fmt = textGetString("Memcard2NotFormatted");
        usprintf(text, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 0, 0, 0, 0, 0, 0);
        hudShowMsg(hudHeaderUni, text, hudFooterUni, flareAlpha_00486CB0, 0, 0);
        break;
    }
    case 10: {
        unsigned short *fmt = textGetString("MemcardFormat");
        usprintf(text, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 137.0f, 0, 0, 0, 0, 0);
        int answer = hudRunYesNo(text, 60, -1, 0, 0);
        if (answer == 1) {
            configState = 3;
        } else if (answer == 2) {
            waiting = 1;
            MCA_Cmd(9, MCA_Port, MCA_Slot, 0);
            configState = 11;
            delayCount = 120;
            wasFormatting = 1;
        }
        break;
    }
    case 11:
        waiting = 1;
        if (MCA_Result < 0) {
            resetWithClose();
            configState = 32;
        }
        if (MCA_Busy() || delayCount >= 0)
            break;
        wasFormatting = 0;
        configState = 14;
        configFormatted = 1;
        break;
    case 12:
        MCA_Cmd(8, MCA_Port, MCA_Slot, (ptrint)&blocksFree);
        configState = 13;
        break;
    case 13:
        if (MCA_Busy())
            break;
        if (MCA_Result < 0) {
            resetWithClose();
            configState = 32;
            break;
        }
        configState = 14;
        break;
    case 14:
        waiting = 1;
        MCA_Cmd(8, MCA_Port, MCA_Slot, (ptrint)&blocksFree);
        MCA_Cmd(11, (ptrint)"/BASLUS-20565", 0, 0);
        MCA_Cmd(10, (ptrint)"/BASLUS-20565", 0, 0);
        MCA_Cmd(6, (ptrint)"*", 0, 0);
        configState++;
        break;
    case 15: {
        waiting = 1;
        if (MCA_Busy())
            break;
        if (MCA_Result < 0) {
            resetWithClose();
            configState = 32;
            break;
        }
        if (configFormatted) {
            configState = 21;
            break;
        }
        int saves = 0;
        for (i = 0; i < MCA_Result; i++) {
            if ((unsigned char)MCA_DirContents[i].name[0] != '.' && strstr(MCA_DirContents[i].name, "slot"))
                saves++;
        }
        if (MCA_Result - saves < 6) {
            if (MCA_Result == 2)
                configState = 21;
            else
                configState = 19;
        } else {
            configState = 16;
        }
        break;
    }
    case 16: {
        memset(slotsCorrupted, 0, sizeof(slotsCorrupted));
        waiting = 1;
        int badSaves = 0;
        int badFiles = 0;
        for (i = 0; i < MCA_Result; i++) {
            if (strcmp(configFileName, MCA_DirContents[i].name) == 0 && MCA_DirContents[i].fileSizeByte != 0xFC) {
                badFiles = 1;
            } else if (strcmp("icon.sys", MCA_DirContents[i].name) == 0 && MCA_DirContents[i].fileSizeByte != 964) {
                badFiles = 1;
                break;
            } else if (strcmp("icon.ico", MCA_DirContents[i].name) == 0 && MCA_DirContents[i].fileSizeByte != 0x1F6E0) {
                if (!MC_Debug)
                    badFiles = 1;
            } else if (strstr(MCA_DirContents[i].name, "slot") && MCA_DirContents[i].fileSizeByte != 0xB29C8) {
                slotsCorrupted[i] = 1;
                badSaves = 1;
            }
        }
        if (badFiles)
            configState = 19;
        else if (badSaves)
            configState = 17;
        else if (atBoot)
            configState = 26;
        else
            configState = 29;
        break;
    }
    case 17:
        waiting = 0;
        usprintf(hudFooterUni, textGetString("MemcardContinueBack"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        hudShowMsg(hudHeaderUni, textGetString("ConfigBadSlotSize1"), hudFooterUni, flareAlpha_00486CB0, 0, 0);
        if (PRESSED(padAcceptButton)) {
            for (i = 0; i < MCA_LastDirCount; i++) {
                if (strstr(MCA_DirContents[i].name, "slot") && slotsCorrupted[i]) {
                    MCA_Cmd(7, (ptrint)MCA_DirContents[i].name, 0, 0);
                    if (dirEntryIsQuickLoad(&MCA_DirContents[i]))
                        resetQuickLoad();
                }
            }
            delayCount = 20;
            configState = 18;
        } else if (PRESSED(padBackButton)) {
            configState = 3;
        }
        break;
    case 18:
        if (MCA_Busy() || delayCount >= 0) {
            waiting = 1;
            break;
        }
        if (MCA_Result < 0) {
            resetWithClose();
            configState = 32;
            break;
        }
        configState = 14;
        break;
    case 19:
        waiting = 0;
        usprintf(hudFooterUni, textGetString("MemcardContinueBack"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        hudShowMsg(hudHeaderUni, textGetString("Memcard2Corrupt"), hudFooterUni, flareAlpha_00486CB0, 0, 0);
        if (PRESSED(padAcceptButton))
            configState = 21;
        else if (PRESSED(padBackButton))
            configState = 3;
        break;
    case 20: {
        waiting = 0;
        usprintf(hudFooterUni, textGetString("ConfigTryAgainDecline"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        unsigned short *fmt = textGetString("Memcard2NeedSpace");
        usprintf(text, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(-1, -1, 0)), totalClusters, 0, 0, 0, 0, 0);
        hudShowMsg(hudHeaderUni, text, hudFooterUni, flareAlpha_00486CB0, 0, 0);
        if (PRESSED(padBackButton)) {
            configState = 30;
        } else if (PRESSED(padAcceptButton)) {
            if (atBoot)
                configState = 3;
            else
                configState = 0;
        }
        break;
    }
    case 21:
        waiting = 1;
        for (i = 0; i < MCA_LastDirCount; i++) {
            if (strstr(MCA_DirContents[i].name, "BASLUS-20565")) {
                MCA_Cmd(7, (ptrint)MCA_DirContents[i].name, 0, 0);
                if (dirEntryIsQuickLoad(&MCA_DirContents[i]))
                    resetQuickLoad();
            }
        }
        MCA_Cmd(0, (ptrint)"icon.sys", 0x202, 0);
        MCA_Cmd(5, (ptrint)iconHeader, 964, 0);
        MCA_Cmd(1, 0, 0, 0);
        sessionMark = -1;
        MCA_Cmd(0, (ptrint)markFileName, 0x202, 0);
        MCA_Cmd(5, (ptrint)&sessionMark, 4, 0);
        MCA_Cmd(1, 0, 0, 0);
        MCA_Cmd(0, (ptrint)configFileName, 0x202, 0);
        MCA_Cmd(5, (ptrint)&MC_GameConfig, 0xFC, 0);
        MCA_Cmd(1, 0, 0, 0);
        cdPos = 0;
        iconBytes = 0;
        configState = 22;
        break;
    case 22:
        waiting = 1;
        if (MCA_Busy())
            break;
        cdLoadAsync("elf.ico", tempBuffer, (char *)&cdDone, 0x8000, cdPos);
        cdDone = 0;
        configState = 23;
        break;
    case 23: {
        waiting = 1;
        if (!cdDone)
            break;
        MCA_Cmd(0, (ptrint)"icon.ico", 0x203, 0);
        MCA_Cmd(2, cdPos, 0, 0);
        int n = cdPos + 0x8000 > 0x1F6E0 ? 0x76E0 : 0x8000;
        MCA_Cmd(5, (ptrint)tempBuffer, n, 0);
        MCA_Cmd(1, 0, 0, 0);
        iconBytes += n;
        configState = 24;
        break;
    }
    case 24:
        waiting = 1;
        if (MCA_Busy())
            break;
        if (MCA_Result < 0) {
            resetWithClose();
            configState = 32;
            break;
        }
        cdPos += 0x8000;
        if (cdPos >= 0x1F6E0)
            configState = 25;
        else
            configState = 22;
        break;
    case 25:
        waiting = 0;
        if (configFormatted) {
            configState = 29;
            break;
        }
        usprintf(hudFooterUni, textGetString("MemcardContinue"), padAcceptButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        hudShowMsg(hudHeaderUni, textGetString("MemcardInitGood"), hudFooterUni, flareAlpha_00486CB0, 0, 0);
        if (flareDelta_00486CB4 >= 0) {
            if (PRESSED(padAcceptButton)) {
                if (atBoot)
                    flareDelta_00486CB4 = -16;
                else
                    configState = 29;
            }
        } else if (flareAlpha_00486CB0 == 0) {
            configState = 29;
        }
        break;
    case 26:
        delayCount = 120;
        MCA_Cmd(0, (ptrint)configFileName, 1, 0);
        waiting = 1;
        MCA_Cmd(3, (ptrint)&MC_GameConfig, 0xFC, 0);
        MCA_Cmd(1, 0, 0, 0);
        configState++;
        break;
    case 27:
        waiting = 1;
        if (flareDelta_00486CB4 >= 0) {
            if (MCA_Busy() || delayCount >= 0)
                break;
            if (errorCondition || MCA_Result < 0) {
                resetWithClose();
                configState = 32;
                break;
            }
            flareDelta_00486CB4 = -16;
        } else if (flareAlpha_00486CB0 == 0) {
            configState = 29;
        }
        break;
    case 28:
        waiting = 1;
        flareDelta_00486CB4 = -16;
        if (flareAlpha_00486CB0 == 0)
            configState = 29;
        break;
    case 29:
    case 30:
        if (!netNetworkMode)
            popPause(0);
        waiting = 1;
        if (configState == 30) {
            result = lastCardPort = configState = -1;
            resetQuickLoad();
        } else {
            result = 1;
            lastCardSlot = MCA_Slot;
            lastCardPort = MCA_Port;
            configState = -1;
        }
        break;
    case 31:
        if (atBoot)
            usprintf(text, textGetString("Memcard2NoneBoot"), 137.0f, totalClusters, 0, 0, 0, 0, 0, 0);
        else
            usprintf(text, textGetString("Memcard2None"), 137.0f, 0, 0, 0, 0, 0, 0, 0);
        usprintf(hudHeaderUni, textGetString("memcardNoCardsFound"), 137.0f, 0, 0, 0, 0, 0, 0, 0);
        usprintf(hudFooterUni, textGetString("ConfigTryAgainDecline"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        hudShowMsg(hudHeaderUni, text, hudFooterUni, flareAlpha_00486CB0, 0, 0);
        if (flareDelta_00486CB4 >= 0) {
            if (PRESSED(padBackButton)) {
                flareDelta_00486CB4 = -16;
            } else if (PRESSED(padAcceptButton)) {
                resetQuickLoad();
                configState = 0;
                delayCount = 60;
                fakeCardDisplay = 1;
                lastCardPort = -1;
                lastCardSlot = -1;
            }
        } else if (flareAlpha_00486CB0 == 0) {
            configState = 30;
        }
        break;
    case 32:
        if (MCA_Busy())
            break;
        if (MCA_Port != -1 && MCA_Slot != -1) {
            unsigned short *fmt = textGetString("MemcardPS2");
            usprintf(hudHeaderUni, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(MCA_Port, MCA_Slot, originalSlotCount)), 0, 0, 0, 0, 0, 0);
        }
        usprintf(hudFooterUni, textGetString("MemcardBack"), padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        if (wasFormatting) {
            usprintf(text, textGetString("Memcard2BadFormat"), 137.0f, 0, 0, 0, 0, 0, 0, 0);
            hudShowMsg(hudHeaderUni, text, hudFooterUni, flareAlpha_00486CB0, 0, 0);
        } else {
            switch (MCA_Result) {
            case 0:
            default: {
                unsigned short *fmt = textGetString("MemcardMissingError2");
                usprintf(text, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(MCA_Port, MCA_Slot, originalSlotCount)), 0, 0, 0, 0, 0, 0);
                hudShowMsg(hudHeaderUni, text, hudFooterUni, flareAlpha_00486CB0, 0, 0);
                break;
            }
            case -9:
            case -8:
            case -7:
            case -6:
            case -5:
            case -4:
            case -3:
                hudShowMsg(hudHeaderUni, textGetString("ConfigError"), hudFooterUni, flareAlpha_00486CB0, 0, 0);
                break;
            }
        }
        if (PRESSED(padBackButton)) {
            resetQuickLoad();
            MCA_Port = MCA_Slot = -1;
            configState = 3;
        }
        break;
    }

    if (waiting && asyncMode != 5) {
        if (fakeCardDisplay)
            usprintf(hudHeaderUni, textGetString("memcardPS2Search"), 137.0f, 0, 0, 0, 0, 0, 0, 0);
        if (configState == 11) {
            unsigned short *fmt = textGetString("Memcard2FormatWait");
            usprintf(text, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 137.0f, 0, 0, 0, 0, 0);
            hudShowMsg(hudHeaderUni, text, 0, flareAlpha_00486CB0, 0, 0);
        } else {
            hudShowMsg(hudHeaderUni, textGetString("ConfigAccessPost"), 0, flareAlpha_00486CB0, 0, 0);
        }
    }
    return result;
}
