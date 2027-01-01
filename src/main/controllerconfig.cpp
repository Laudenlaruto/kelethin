// The controller configuration screen (unit main/runFrontend), in a file of its own.
#include "../ptrint.h"
#include "net.h"
#include "pad.h"
#include "mcconfig.h"
#include "math3d.h"
#include "texture.h"

extern struct pad pad[4];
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
extern int gameNoDraw;
extern int frontEndRunning;
extern char hudNoDraw;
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
extern int engineDisplayDisable;
extern char *configStrings[9];
extern int buttonValues[14];
int lumpAdd(void *lump, const char *name);
void coreStartLoading(void);
void gameSetDefaultGameConfig(int who);
char *textureLockCacheBuffer(void);
void textureReleaseCacheBuffer(void);

struct ConfigButtons {          // MC_GameConfig, with the four players' buttons as numbers
    char pad00[0x34];
    int button[4][9];
};
// Exact with the second assignment in the "no picture" case: see `row = 0` below.
// Runs the controller configuration screen: loads its picture, moves the selection over the nine actions (up and down, with a bar
// that slides), and in the second mode binds the next button pressed to the action, swapping it with the action that had it.
void frontendRunControllerConfig(void)
{
    int moved = 0;
    int i, j;
    if (inGameConfigShuttingDown) {
        if (finishFrameCount == 3) {
            lumpUnload(myLumpBuffer);
            textureReleaseCacheBuffer();
            frontendControllerConfigRunning = 0;
        }
        finishFrameCount++;
        return;
    }
    if (!initializedLump) {
        engineDisplayDisable = 10;
        if (!myLumpBuffer) {
            myLumpBuffer = (void *)(((ptrint)textureLockCacheBuffer() + 0xFF) & ~0xFF);
        } else if (!askedForConfigLoad) {
            askedForConfigLoad = 1;
            cdLoadAsync("config.lmp", myLumpBuffer, &configLumpLoaded, 0, 0);
        } else if (configLumpLoaded) {
            initializedLump = 1;
            lumpAdd(myLumpBuffer, "config.lmp");
        }
    }
    if (!initializedLump)
        return;
    unsigned short text[0x100];
    unsigned short icons[14][2];
    for (i = 0; i < 14; i++) {
        icons[i][0] = 0x7B + i;
        icons[i][1] = 0;
    }
    if (configMode == 0) {
        if (t_00484C80 == 0.0f) {
            if (pad[curFocus].repeat & 0x101000) {
                if (curSel) {
                    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_toggle.anm"), 0, 1.0f);
                    newSel = curSel - 1;
                }
            }
            if (pad[curFocus].repeat & 0x204000) {
                if (curSel < 8) {
                    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_toggle.anm"), 0, 1.0f);
                    newSel = curSel + 1;
                }
            }
        } else if (t_00484C80 == 1.0f) {
            t_00484C80 = 0.0f;
            curSel = newSel;
        }
        if (curSel != newSel) {
            if (t_00484C80 == 0.0f)
                moved = 1;
            t_00484C80 += 0.25f;
            if (t_00484C80 > 1.0f)
                t_00484C80 = 1.0f;
        }
        if (t_00484C80 == 0.0f) {
            if (pad[curFocus].pressed & padAcceptButton) {
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
                configMode = 1;
            }
        }
        if (pad[curFocus].pressed & 0x80) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
            gameSetDefaultGameConfig(curFocus);
        }
        if ((pad[curFocus].pressed & padBackButton) || !pad[curFocus].timeout) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_back.anm"), 0, 1.0f);
            curFocus = 0;
            gameNoDraw = 0;
            coreStartLoading();
            hudNoDraw = 0;
            inGameConfigShuttingDown = 1;
            return;
        }
        fontStart(frontEndRunning ? (Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt") : smallFont, 7, 0x64464646, -1);
        usprintf(text, textGetString("SelectDefaultsBack"), (float)padAcceptButtonFontChar, 125.0f, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        fontPrintCenteredu(320, 399, text, 1000000);
        fontEnd();
    } else if (configMode == 1) {
        fontStart(frontEndRunning ? (Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt") : smallFont, 7, 0x64464646, -1);
        fontPrintCenteredu(320, 360, textGetString("newConfigButton"), 1000000);
        fontColor(0x802D5049, -1, 0);
        fontPrintCenteredu(320, 377, textGetString(configStrings[curSel]), 1000000);
        fontEnd();
        for (i = 0; i < 14; i++) {
            if (pad[curFocus].pressed & buttonValues[i]) {
                for (j = 0; j < 9; j++) {
                    if (((ConfigButtons *)&MC_GameConfig)->button[curFocus][j] == buttonValues[i])
                        break;
                }
                int old = ((ConfigButtons *)&MC_GameConfig)->button[curFocus][curSel];
                ((ConfigButtons *)&MC_GameConfig)->button[curFocus][curSel] = buttonValues[i];
                if (j != 9)
                    ((ConfigButtons *)&MC_GameConfig)->button[curFocus][j] = old;
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
                configMode = 0;
                break;
            }
        }
    }
    textureDrawBorder(342, 117, 268, 217, 6, 0x80808080, (char *)(frontEndRunning ? "frontend.lmp" : 0), 1, 0);
    Font *font = frontEndRunning ? (Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt") : smallFont;
    fontStart(font, 6, 0x802D5049, -1);
    usprintf(text, textGetString("PlayerConfiguration"), (float)(curFocus + 1), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    fontPrintCenteredu(475, 47, text, 1000000);
    int row;
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 14; j++) {
            if (buttonValues[j] == ((ConfigButtons *)&MC_GameConfig)->button[curFocus][i])
                break;
        }
        if (j == 14) {
            i = 14;
            row = 0;            // without effect; retail made the conditional move only after the arm had lost a second statement (0x1CA120)
        }
        if (i != curSel && configMode)
            fontColor(0x80162824, 64, 0);
        else
            fontColor(0x802D5049, -1, 0);
        row = i * 23 + 118;
        fontPrintu(360, row, icons[j], 1000000);
        fontPrintu(392, row, textGetString(configStrings[i]), 1000000);
    }
    fontColor(0x80323232, -1, 0);
    fontPrintu(104 - fontStringSizeu(font, textGetString("cstatic_move"), 1000000), 279, textGetString("cstatic_move"), 1000000);
    fontPrintu(134 - fontStringSizeu(font, textGetString("cstatic_inventory"), 1000000), 313, textGetString("cstatic_inventory"), 1000000);
    fontPrintu(250, 280, textGetString("cstatic_camera"), 1000000);
    fontPrintu(224, 312, textGetString("cstatic_pause"), 1000000);
    fontPrintu(82 - fontStringSizeu(font, textGetString("cstatic_spells"), 1000000), 246, textGetString("cstatic_spells"), 1000000);
    fontEnd();
    float from = (float)(curSel * 23 + 118);
    float to = (float)(newSel * 23 + 118);
    float y = (float)((int)(from + (to - from) * evalHermite(t_00484C80, 0.0f, 1.0f, 0.0f, 0.0f)) + 14);
    rectangleDraw(349, (int)(y - 11.0f), 603, (int)(y + 13.0f), 6, 0x50111824);
    textureDrawBorder(340, 42, 270, 40, 6, 0x80808080, (char *)(frontEndRunning ? "frontend.lmp" : 0), 0, 0);
    textureDrawBorder(342, 117, 268, 217, 6, 0x80808080, (char *)(frontEndRunning ? "frontend.lmp" : 0), 0, 1);
    textureDrawColor((_texture *)(frontEndRunning ? lumpFindResource("frontend.lmp", "dualshock2.tex") : (void *)lumpFind(myLumpBuffer, "dualshock2.tex")->offset), 0, 0, 6, 0x80808080);
    if (moved)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
}
