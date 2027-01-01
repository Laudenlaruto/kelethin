// runBrowser (unit main/convertPointersToIndicies): the list of saved games on the memory card: moves over the slots, asks before it overwrites or
#include "../ptrint.h"
#include "sdk.h"
#include "saveslot.h"
#include "pad.h"
struct Font;
struct AnimationHeader;
class GameObject;

extern sceMcTblGetDir sortedDir[];
extern InfoHeader slotInfoHeaders[];
extern sceCdCLOCK sortedTimes[][2];
extern int sortedPlayerRace[][4];
extern int sortedDirCount;
extern struct pad netLocalPad[4];
extern struct pad pad[4];               // the variable hides the type name
extern signed char whichPad;
extern signed char netNetworkMode;
extern signed char fullLaunchOK;
extern signed char MC_Debug;
extern signed char language;
extern int browserState;
extern int browserSlot;
extern int browserOverwrite;
extern int browserDelete;
extern int blocksFree;
extern int slotClusters;
extern int asyncMode;
extern int delayCount;
extern int errorCondition;
extern int flareAlpha_00486CB0;
extern int flareDelta_00486CB4;
extern int frontEndRunning;
extern int MCA_Port;
extern int MCA_Slot;
extern int MCA_Result;
extern int padAcceptButton;
extern int padAcceptButtonFontChar;
extern int padBackButton;
extern int padBackButtonFontChar;
extern unsigned short hudHeaderUni[];
extern char *raceStrings[10];
extern Font *smallFont;
// the function's own static variables
extern int newSlot asm("newSlot.1189");
extern int relativeSlot asm("relativeSlot.1190");
extern int startSlot asm("startSlot.1191");
extern int newStartSlot asm("newStartSlot.1192");
extern int newBrowserState asm("newBrowserState.1193");
extern float t asm("t.1194");

extern "C" int strcmp(const char *, const char *);
extern "C" int sprintf(char *, const char *, ...);
unsigned short *textGetString(char *name);
unsigned short *getLongLevelName(char *path);
void ustrcpy(unsigned short *dst, char *src);
void ustrcat(unsigned short *dst, char *src);
void ustrcat(unsigned short *dst, unsigned short *src);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void usprintf(unsigned short *dst, char *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
unsigned short *memcardTitle(unsigned short *buf);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float v);
void *lumpFindResource(char *lump, char *name);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd(void);
void fontColor(unsigned int color, int a, int b);
void fontPrint(int x, int y, char *text, int color);
void fontPrintu(int x, int y, unsigned short *text, int color);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
int fontPrintWrapCenteredu(int x, int y, unsigned short *text, int w, int a, int b, int c);
void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags);
void textureDrawBorder(int x, int y, int w, int h, int color, unsigned int flags, char *unused, int a, int b);
float evalHermite(float t, float p0, float p1, float m0, float m1);
char *getSlotName(int port, int slot, char *maxSlots);
int dirEntryIsQuickLoad(sceMcTblGetDir *e);
void resetQuickLoad(void);
void resetWithClose(void);
void pushPause(void);
void popPause(int clear);
void generateSortedListAndInfoHeaders(void);
void patchSortedListWithLocalTime(void);
int cdIsBusy(void);
int MCA_Busy(void);
void MCA_Cmd(int a, ptrint b, int c, ptrint d);

#define PLAY(name) soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), 0, 1.0f)
#define FONT (frontEndRunning ? (Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt") : smallFont)
#define ALPHA(color) ((flareAlpha_00486CB0 << 24) | (color))
#define ACCEPT (pressed & padAcceptButton)
#define BACK (pressed & padBackButton)
#define ACCEPT_BACK padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0
#define BACK_ONLY padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0

// The value of two decimal digits.
#define fromBcd(b) (((b) >> 4) * 10 + ((b) & 0xF))

// Returns 1 with the chosen slot in browserSlot, -1 when the player goes back, -2 to check the card again, 0 while it runs.
int runBrowser(unsigned short *title)
{
    char number[0x100];
    unsigned short buf[0x100];

    fontStart(FONT, 6, ALPHA(0x1E6464), -1);
    int waiting = 0;
    int failed = 0;
    int showList = 1;
    delayCount--;
    if (frontEndRunning)
        delayCount--;
    if (errorCondition && browserState != 15) {
        browserState = 15;
        resetWithClose();
    }
    int pressed = netLocalPad[whichPad].pressed;
    int repeated = netLocalPad[whichPad].repeat;
    if (browserState == 0) {
        flareAlpha_00486CB0 = 0x80;
        flareDelta_00486CB4 = 8;
    }
    flareAlpha_00486CB0 += flareDelta_00486CB4;
    if (flareAlpha_00486CB0 >= 0x80)
        flareAlpha_00486CB0 = 0x7F;
    else if (flareAlpha_00486CB0 < 0)
        flareAlpha_00486CB0 = 0;

    switch (browserState) {
    case 0:
        pushPause();
        delayCount = 60;
        newBrowserState = -1;
        browserState++;
        waiting = 1;
        browserOverwrite = 0;
        browserDelete = 0;
        break;
    case 1:
        waiting = 1;
        if (MCA_Busy() || delayCount > 0)
            break;
        browserDelete = 0;
        browserSlot = 0;
        relativeSlot = 0;
        startSlot = 0;
        newStartSlot = 0;
        t = 0.0f;
        newSlot = 0;
        MCA_Cmd(10, (ptrint)"/BASLUS-20565", 0, 0);
        MCA_Cmd(6, (ptrint)"*", 0, 0);
        browserState++;
        break;
    case 2:
        waiting = 1;
        if (MCA_Busy() || delayCount > 0)
            break;
        if (MCA_Result < 0) {
            browserState = 15;
        } else {
            generateSortedListAndInfoHeaders();
            browserState++;
        }
        break;
    case 3:
        waiting = 1;
        if (MCA_Busy() || delayCount > 0 || cdIsBusy())
            break;
        if (flareDelta_00486CB4 > 0) {
            patchSortedListWithLocalTime();
            if (asyncMode == 3 && sortedDirCount == 0)
                newBrowserState = 8;
            else
                newBrowserState = browserState + 1;
            flareDelta_00486CB4 = -16;
        } else if (flareAlpha_00486CB0 == 0) {
            flareDelta_00486CB4 = 8;
            browserState = newBrowserState;
        }
        break;
    case 4:
        fontColor(ALPHA(0x3C4646), -1, 0);
        if (startSlot + relativeSlot == sortedDirCount) {
            if (asyncMode == 2)
                usprintf(buf, textGetString("MemcardSelectBack"), ACCEPT_BACK);
            else
                usprintf(buf, textGetString("MemcardBack"), BACK_ONLY);
        } else if (asyncMode != 2) {
            if (asyncMode == 3 && strcmp("gameComplete", slotInfoHeaders[browserSlot].name) == 0)
                usprintf(buf, textGetString("MemcardBack"), BACK_ONLY);
            else
                usprintf(buf, textGetString("MemcardSelectBack"), ACCEPT_BACK);
        } else {
            usprintf(buf, textGetString("MemcardSelectDeleteBack"), padAcceptButtonFontChar, 125.0f, padBackButtonFontChar, 0, 0, 0, 0, 0);
        }
        fontPrintCenteredu(320, 320, buf, 1000000);
        if (flareDelta_00486CB4 > 0) {
            if (t == 0.0f) {
                int moved = 0;
                if (repeated & 0x101000) {
                    if (relativeSlot == 0) {
                        if (startSlot && newStartSlot == startSlot)
                            newStartSlot--;
                    } else {
                        moved = 1;
                        newSlot = relativeSlot - 1;
                    }
                } else if (repeated & 0x204000) {
                    int slot = startSlot + relativeSlot;
                    if (((asyncMode != 2 && slot < sortedDirCount - 1) || (asyncMode == 2 && slot < sortedDirCount)) && browserSlot < 9) {
                        if (relativeSlot == 4) {
                            if (newStartSlot == startSlot)
                                newStartSlot++;
                        } else {
                            moved = 1;
                            newSlot = relativeSlot + 1;
                        }
                    }
                }
                if (newStartSlot != startSlot) {
                    startSlot = newStartSlot;
                    moved = 1;
                }
                if (moved)
                    PLAY("menu_main_toggle.anm");
            }
            if (t == 1.0f) {
                t = 0.0f;
                relativeSlot = newSlot;
            } else if (newSlot != relativeSlot) {
                t += 0.15f;
                if (frontEndRunning)
                    t += 0.15f;
                if (t > 1.0f)
                    t = 1.0f;
            }
            if (t == 0.0f) {
                browserSlot = startSlot + relativeSlot;
                if (ACCEPT) {
                    PLAY("menu_main_accept.anm");
                    if (browserSlot == sortedDirCount) {
                        if (asyncMode == 2) {
                            flareDelta_00486CB4 = -16;
                            newBrowserState = 7;
                        }
                    } else if (asyncMode == 2) {
                        browserState = 5;
                    } else {
                        if (asyncMode == 3 && strcmp("gameComplete", slotInfoHeaders[browserSlot].name) == 0)
                            break;
                        if (asyncMode == 3 && fullLaunchOK) {
                            int i;
                            for (i = 0; i < slotInfoHeaders[browserSlot].players; i++) {
                                if (!pad[i].timeout) {
                                    browserState = 6;
                                    break;
                                }
                            }
                            if (i != slotInfoHeaders[browserSlot].players)
                                break;
                        }
                        flareDelta_00486CB4 = -16;
                        browserState = 11;
                    }
                }
                if ((pressed & 0x80) && asyncMode == 2 && startSlot + relativeSlot != sortedDirCount)
                    browserState = 9;
            }
            if (BACK) {
                flareDelta_00486CB4 = -16;
                newBrowserState = 14;
            }
        } else if (flareAlpha_00486CB0 == 0) {
            if (newBrowserState == 7) {
                MCA_Cmd(8, MCA_Port, MCA_Slot, (ptrint)&blocksFree);
                delayCount = 60;
                flareDelta_00486CB4 = 8;
            }
            browserState = newBrowserState;
        }
        break;
    case 7:
        waiting = 1;
        if (MCA_Busy() || delayCount > 0)
            break;
        if (MCA_Result < 0) {
            browserState = 15;
            resetWithClose();
        } else if (flareDelta_00486CB4 > 0) {
            if (slotClusters > blocksFree) {
                flareAlpha_00486CB0 = 0x80;
                waiting = 0;
                unsigned short *fmt = textGetString("MemcardNeedFreeSpaceBrowser");
                usprintf(buf, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(-1, -1, 0)), slotClusters, 0, 0, 0, 0, 0);
                fontPrintWrapCenteredu(320, 248, buf, 469, -100, 600, 16);
                fontColor(0x8A3C4646, -1, 0);
                usprintf(buf, textGetString("ConfigTryAgainDecline"), ACCEPT_BACK);
                fontPrintCenteredu(320, 320, buf, 1000000);
                if (BACK)
                    browserState = 4;
                if (ACCEPT)
                    browserState = 13;
            } else {
                flareDelta_00486CB4 = -16;
            }
        } else if (flareAlpha_00486CB0 == 0) {
            browserState = 12;
        }
        break;
    case 5:
        usprintf(buf, textGetString("MemcardConfirmOverwrite"), browserSlot + 1, 0, 0, 0, 0, 0, 0, 0);
        fontPrintCenteredu(320, 264, buf, 1000000);
        fontColor(0x8A3C4646, -1, 0);
        usprintf(buf, textGetString("MemcardContinueBack"), ACCEPT_BACK);
        fontPrintCenteredu(320, 320, buf, 1000000);
        if (BACK) {
            browserState = 4;
        } else if (ACCEPT) {
            browserState = 11;
            browserOverwrite = 1;
            flareDelta_00486CB4 = -16;
        }
        break;
    case 6: {
        int i;
        for (i = 0; i < slotInfoHeaders[browserSlot].players; i++) {
            if (!pad[i].timeout)
                break;
        }
        if (BACK) {
            browserState = 4;
        } else if (i == slotInfoHeaders[browserSlot].players) {
            browserState = 4;
        } else {
            usprintf(buf, textGetString("MemcardNeedPad"), slotInfoHeaders[browserSlot].players, slotInfoHeaders[browserSlot].players, 137.0f, 0,
                     0, 0, 0, 0);
            fontPrintWrapCenteredu(320, 247, buf, 450, 16, 580, 21);
            fontColor(0x8A3C4646, -1, 0);
            usprintf(buf, textGetString("MemcardBack"), BACK_ONLY);
            fontPrintCenteredu(320, 320, buf, 1000000);
        }
        break;
    }
    case 8:
        fontColor(0x8A3C4646, -1, 0);
        usprintf(buf, textGetString("MemcardBack"), BACK_ONLY);
        fontPrintCenteredu(320, 320, buf, 1000000);
        if (BACK)
            browserState = 14;
        break;
    case 9:
        fontPrintCenteredu(320, 247, textGetString("MemcardConfirmDelete"), 1000000);
        usprintf(buf, textGetString("MemcardDeleteSlot"), browserSlot + 1, 0, 0, 0, 0, 0, 0, 0);
        fontPrintCenteredu(320, 264, buf, 1000000);
        fontColor(0x8A3C4646, -1, 0);
        usprintf(buf, textGetString("MemcardYesBack"), ACCEPT_BACK);
        fontPrintCenteredu(320, 320, buf, 1000000);
        if (flareDelta_00486CB4 > 0) {
            if (BACK)
                browserState = 4;
            else if (ACCEPT)
                flareDelta_00486CB4 = -16;
        } else if (flareAlpha_00486CB0 == 0) {
            waiting = 1;
            delayCount = 240;
            flareDelta_00486CB4 = 8;
            browserDelete = 1;
            MCA_Cmd(7, (ptrint)sortedDir[browserSlot].name, 0, 0);
            if (dirEntryIsQuickLoad(&sortedDir[browserSlot]))
                resetQuickLoad();
            browserState = 1;
        }
        break;
    case 10:
        break;
    case 11:
        MCA_Cmd(10, (ptrint)"/BASLUS-20565", 0, 0);
        browserState = 12;
        break;
    case 12:
        if (MCA_Busy())
            break;
        if (MCA_Result < 0) {
            browserState = 15;
            resetWithClose();
        } else if (flareDelta_00486CB4 == 0 || flareAlpha_00486CB0 == 0) {
            if (!netNetworkMode)
                popPause(0);
            browserState = 0;
            return 1;
        }
        break;
    case 13:
    case 14: {
        showList = 0;
        if (MCA_Busy())
            break;
        if (!netNetworkMode)
            popPause(0);
        if (browserState == 13) {
            browserState = 0;
            return -2;
        }
        browserState = 0;
        return -1;
    }
    case 15:
        flareAlpha_00486CB0 = 0x80;
        fontColor(0x8A3C4646, -1, 0);
        showList = 0;
        usprintf(buf, textGetString("MemcardContinueBack"), ACCEPT_BACK);
        fontPrintCenteredu(320, 320, buf, 1000000);
        failed = 1;
        if (ACCEPT) {
            failed = 0;
            MCA_Cmd(8, MCA_Port, MCA_Slot, (ptrint)&blocksFree);
            resetQuickLoad();
            browserState = 13;
        } else if (BACK) {
            browserState = 14;
            resetQuickLoad();
        }
        break;
    }
    fontEnd();

    if (failed) {
        fontStart(FONT, 6, 0x801E6464, -1);
        usprintf(buf, textGetString("MemcardError"), 137.0f, 0, 0, 0, 0, 0, 0, 0);
        fontPrintCenteredu(320, 196, buf, 1000000);
        fontColor(0x80323C3C, -1, 0);
        unsigned short *fmt = textGetString("MemcardMissingError2");
        usprintf(buf, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 0, 0, 0, 0, 0, 0);
        fontPrintWrapCenteredu(320, 230, buf, 450, -100, 500, 15);
        fontEnd();
    }
    if (!waiting) {
        fontPrintCenteredu(320, 110, title, 1000000);
    }
    if (waiting) {
        memcardTitle(hudHeaderUni);
        if (browserDelete && delayCount > 90.0f) {
            unsigned short *fmt = textGetString("memcardDeleteGame");
            usprintf(buf, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 137.0f, 0, 0, 0, 0, 0);
            hudShowMsg(hudHeaderUni, buf, 0, flareAlpha_00486CB0, 0, 0);
        } else {
            hudShowMsg(hudHeaderUni, textGetString("ConfigAccessPost"), 0, flareAlpha_00486CB0, 0, 0);
        }
    } else if (showList) {
        textureDrawBorder(61, 126, 519, 97, 6, ALPHA(0x616369), frontEndRunning ? (char *)"frontend.lmp" : 0, 1, 0);
        fontStart(FONT, 6, 0x801E6464, -1);
        fontColor(ALPHA(0x323C3C), -1, 0);
        if (asyncMode != 2 && sortedDirCount == 0) {
            fontColor(ALPHA(0x1E6464), -1, 0);
            unsigned short *fmt = textGetString("MemcardNoLevels");
            usprintf(buf, fmt, 137.0f, TEXT_ARGUMENT(getSlotName(-1, -1, 0)), 0, 0, 0, 0, 0, 0);
            fontPrintWrapCenteredu(320, 264, buf, 500, -100, 580, 21);
        } else {
            for (int i = 0; i < 5; i++) {
                if (startSlot + i >= 10)
                    break;
                sprintf(number, "%d.", startSlot + i + 1);
                if (language)       // the same position in every language
                    fontPrint(77, 128 + i * 17, number, 100000);
                else
                    fontPrint(77, 128 + i * 17, number, 100000);
                if (startSlot + i == sortedDirCount) {
                    if (asyncMode == 2)
                        fontPrintu(100, 128 + i * 17, textGetString("MemcardNewSave"), 1000000);
                } else if (startSlot + i < sortedDirCount) {
                    int hour = fromBcd(sortedTimes[startSlot + i][0].hour);
                    int afternoon = 0;
                    if (hour >= 12)
                        afternoon = 1;
                    if (hour >= 13)
                        hour -= 12;
                    if (hour == 0)
                        hour = 12;
                    fontPrintu(100, 128 + i * 17, getLongLevelName(slotInfoHeaders[startSlot + i].name), 1000000);
                    sprintf(number, "%d/%d/%d", fromBcd(sortedTimes[startSlot + i][0].month), fromBcd(sortedTimes[startSlot + i][0].day),
                            fromBcd(sortedTimes[startSlot + i][0].year) + 2000);
                    fontPrint(365, 128 + i * 17, number, 100000);
                    sprintf(number, "%d:%s%d%s", hour, fromBcd(sortedTimes[startSlot + i][0].minute) < 10 ? "0" : "",
                            fromBcd(sortedTimes[startSlot + i][0].minute), afternoon ? "pm" : "am");
                    fontPrint(487, 128 + i * 17, number, 100000);
                    if (dirEntryIsQuickLoad(&sortedDir[startSlot + i]) && browserState != 12)
                        fontPrint(559, 130 + i * 17, "*", 100000);
                }
            }
        }
        if (browserSlot < sortedDirCount && browserState != 12 && browserState != 11 && browserState != 5 && browserState != 6
            && browserState != 9) {
            int indent = 0;
            if (language == 4)
                indent = 15;
            fontPrintu(220 - indent, 247, textGetString("MemcardSavePlayers"), 1000000);
            fontPrintu(220 - indent, 264, textGetString("MemcardDifficulty"), 1000000);
            if (MC_Debug)
                fontPrintu(100, 281, textGetString("MemcardSaveTime"), 1000000);
            if (MC_Debug) {
                unsigned int seconds = slotInfoHeaders[browserSlot].playSeconds;
                int hours = seconds / 3600;
                int minutes = seconds / 60 - hours * 60;
                if (minutes == 0)
                    minutes = 1;
                if (hours) {
                    if (language == 0 || language == 1 || language == 3)
                        usprintf(buf, textGetString("MemcardBrowseHours"), hours, TEXT_ARGUMENT((hours == 1 ? "" : "s")), minutes, TEXT_ARGUMENT((minutes == 1 ? "" : "s")),
                                 0, 0, 0, 0);
                    else if (language == 4)
                        usprintf(buf, textGetString("MemcardBrowseHours"), hours, TEXT_ARGUMENT((hours == 1 ? "" : "n")), minutes, TEXT_ARGUMENT((minutes == 1 ? "" : "n")),
                                 0, 0, 0, 0);
                    else if (language == 2)
                        usprintf(buf, textGetString("MemcardBrowseHours"), hours, TEXT_ARGUMENT((hours == 1 ? "a" : "e")), minutes,
                                 TEXT_ARGUMENT((minutes == 1 ? "o" : "i")), 0, 0, 0, 0);
                    else
                        usprintf(buf, textGetString("MemcardBrowseHours"), hours, TEXT_ARGUMENT(""), minutes, TEXT_ARGUMENT(""), 0, 0, 0, 0);
                    fontPrintu(320 + indent, 281, buf, 1000000);
                } else if (minutes || seconds) {
                    if (language == 0 || language == 1 || language == 3)
                        usprintf(buf, textGetString("MemcardBrowseMinutes"), minutes, TEXT_ARGUMENT((minutes < 2 ? "" : "s")), 0, 0, 0, 0, 0, 0);
                    else if (language == 4)
                        usprintf(buf, textGetString("MemcardBrowseMinutes"), minutes, TEXT_ARGUMENT((minutes < 2 ? "" : "n")), 0, 0, 0, 0, 0, 0);
                    else if (language == 2)
                        usprintf(buf, textGetString("MemcardBrowseMinutes"), minutes, TEXT_ARGUMENT((minutes < 2 ? "o" : "i")), 0, 0, 0, 0, 0, 0);
                    else
                        usprintf(buf, textGetString("MemcardBrowseMinutes"), minutes, TEXT_ARGUMENT(""), 0, 0, 0, 0, 0, 0);
                    fontPrintu(320 + indent, 281, buf, 1000000);
                } else {
                    fontPrintu(320 + indent, 281, textGetString("MemcardBrowseNone"), 1000000);
                }
            }
            if (slotInfoHeaders[browserSlot].players >= 2) {
                usprintf(buf, ":  %d", slotInfoHeaders[browserSlot].players, 0, 0, 0, 0, 0, 0, 0);
            } else {
                ustrcpy(buf, ":  1 (");
                ustrcat(buf, textGetString(raceStrings[sortedPlayerRace[browserSlot][0]]));
                ustrcat(buf, ")");
            }
            fontPrintu(320 + indent, 247, buf, 1000000);
            unsigned short *difficulty;
            switch (slotInfoHeaders[browserSlot].difficulty) {
            case 1:
                difficulty = textGetString("memcardDifficulty1");
                break;
            case 2:
                difficulty = textGetString("memcardDifficulty2");
                break;
            case 3:
                difficulty = textGetString("memcardDifficulty3");
                break;
            case 0:
            default:
                difficulty = textGetString("MemcardDifficulty1");
                break;
            }
            fontPrintu(320 + indent, 264, difficulty, 1000000);
        }
        fontEnd();
        if (!waiting) {
            float from = relativeSlot * 17 - 13;
            float to = newSlot * 17 - 13;
            float y = from + (to - from) * evalHermite(t, 0.0f, 1.0f, 0.0f, 0.0f);
            rectangleDraw(66, (int)y + 146, 574, (int)y + 165, 6, ((int)(flareAlpha_00486CB0 * (1.0f / 128.0f) * 64.0f) << 24) | 0x366876);
        }
        textureDrawBorder(61, 126, 519, 97, 6, ALPHA(0x616369), frontEndRunning ? (char *)"frontend.lmp" : 0, 0, 1);
    }
    if (!waiting)
        hudShowMsg(0, 0, 0, flareAlpha_00486CB0, 569, 196);
    return 0;
}
