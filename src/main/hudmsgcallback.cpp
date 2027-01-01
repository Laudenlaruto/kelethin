// Unit main/hudMsgCallback: the HUD (messages, gold, quick-spell menus, compass, bust, fades).
extern float coreInterfaceBrightness[4];
#include "../ptrint.h"
#include "pad.h"
#include "net.h"
#include "inventory.h"
#include "mcconfig.h"
#include "hud.h"
#include "texture.h"
#include "vec.h"

extern struct pad pad[4];
extern char levelName[];
extern Font *defaultFont;
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd();
extern Font *mediumFont;
extern int padAcceptButtonFontChar;
unsigned short *textGetString(char *name);
void ustrcpy(unsigned short *dst, unsigned short *src);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g,
              float h);
void usprintf(unsigned short *dst, char *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
void textureDrawBorder(int x, int y, int w, int h, int color, unsigned int flags, char *unused, int a, int b);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void *lumpFindResource(char *lump, char *name);

int netSendMessage(int handle, unsigned char *buf, int len);
int netPlayerIsLocal(int p);

extern int hudMsgHandle;
extern int netWaitMsgHandler;
extern char netNetworkMode;
extern int engineScreenSlide;
extern int fadeDownVal;
extern unsigned short infoMessage[];
extern short infoMessageTimer;
extern char infoMessageAlways;
extern char interfaceOn;
extern char helpMessageOn;
extern char multiHelpMessageOn[4];
extern char multiRelease[4];
extern int yesNoPos[4];
extern int activeDelay[4];

extern int multiSide[4];                // which side of the screen player p's help window is on
extern unsigned short *multiTitle[4];
extern unsigned short *multiBody[4];
void coreInterfaceFlare(int p);

extern int frameNm;

extern _texture *crystalTex[4];         // the coloured gem of each player
extern float bustAlpha;
extern char hudBustCovered;
extern char hudNetWaiting;
void engineAddTask(void (*task)(), int priority, char *name, int flags);

extern int controlPaused;               // frames the pad is dead for after a message opens
extern unsigned short *title;           // the help window's texts
extern unsigned short *body;
extern int nmPlayersAlive;
extern int playersAlive[4];
int soundMakeSequenceUnpausable(int seq);

extern int fadeTimer[4][7];             // per player: the countdowns of the fading HUD icons

extern struct pad netLocalPad[4];
extern int padAcceptButton;
extern short gameDeathTimerSingle[4];   // frames until a dead player's respawn
extern char cutMode;
int DLG_Active(void);
int playerGetMarkerColor(int p, int alpha);

void drawGold(void);
void runHUD(int p);
void helpfulMessagesDraw(void);
void drawBust(void);
void drawCompass(void);
void doNetCamToggle(void);
extern int coreLoading;
void hudRunNoControllers(int p);

void gameNetKick(int p);
extern int gameBailFromGameLoop;
extern char playerSelectCount;
extern int frontEndRunning;
extern char hudNoController;

extern int netTrouble;                  // frames the connection has been bad for
extern char netKickedOut;
extern int coreLoading;
extern int drawFrameNm;
extern int gameBailFromGameLoop;
void gameNetKick(int p);
int netPlayerIsConnected(int p);
void drawGold(void);
void runHUD(int p);
void helpfulMessagesDraw(void);
void drawBust(void);
void drawCompass(void);
void hudRunNoControllers(int p);

extern "C" float powf(float, float);

extern char hudNoDraw;
extern char coreLoadingScreenRunning;
extern int gameNoDraw;
extern char drawCompassOn;
extern unsigned short drawCompassTitle[];
extern Point3 drawCompassPoint;

extern char drawBustOn;
extern char drawBustTexName[];
extern unsigned short drawBustTitle[];
extern int drawBustCur;
extern int drawBustMax;
extern "C" char *strcpy(char *dst, const char *src);

extern char powerOffMode;
extern char playerSelectCount;
extern int frontEndRunning;
extern char hudNoController;
extern "C" int strcmp(const char *a, const char *b);

extern Font *smallFont;

#include "player.h"
int playerGetSkillRank(int p, int skill);

#include "gameobject.h"
extern char recallOn;
extern int gameControlPaused;
extern int gamePause;
extern char particlesPaused;
void netBlankControllerButtons(int p, int a, int b);
void debugRecall(int n);
void debugClearStartMenu(void);
int soundGetStreamPlayStatus(int stream);
void soundFadeStream(int stream);
void netDisconnectPlayer(int p);

// hudMsgCallback is in isolated.cpp.

extern int levelUpFade[4];
void inventoryStart(int p, int levelUp);
void givePlayerExperience(int p, int amount);
int jumpGateJumping(void);
int engineTaskActive(char *name);
int scriptStart(char *name);
extern char drawCompassOn;
extern char drawBustOn;
extern char MC_Debug;

#include "math3d.h"
#include "world.h"
extern int validLocalPlayer;
void matRot(Matrix34 *m, int axis, short angle);
void matIdent(Matrix34 *m);
void modelSetNoZRead(void);
void modelResetOptionalParams(void);

extern int bossMeterCurrent;            // the boss's health, bossMeterMax its largest value so far
extern int bossMeterMax;
extern int bossMeterAlpha;
extern char bossMeterName[];            // the text key of the boss's name
void textureSmoothBorder(int x, int y, int w, int h, int a, unsigned int color, int b, int c, int d);
int fontStringSizeu(Font *f, unsigned short *text, int arg);

unsigned int colorScale(unsigned int color, float scale);
int fontPrintWrapCenteredu(int x, int y, unsigned short *text, int w, int a, int b, int c);

extern "C" int sprintf(char *dst, const char *fmt, ...);
void fontPrint(int x, int y, char *text, int color);
void fontPrintu(int x, int y, unsigned short *text, int color);
int MC_Busy(void);
extern InventoryState quickSpellMenu[4];    // the quick spell menu of each player (as a screen)
extern int spellButtonUp[4];            // the pad button each player scrolls the quick spells up with, and down
extern int spellButtonDown[4];
extern "C" char *strcat(char *dst, const char *src);
void updateCursor(int p, int columns, int rows, int columnWidth, int rowHeight, screenStruct *s, int sound);
int hudGetButtonIcon(int button);

void fontPrintCentered(int x, int y, char *text, int color);
void textureDrawSuperColor(_texture *t, int x, int y, int a, unsigned int color, int x1, int y1, int x2, int y2, char flipU,
                           char flipV);

extern unsigned *glistp;
extern int GLISTSIZE;
extern unsigned long long *gstart;
extern char particlesPaused;
extern int gamePause;
extern int gameControlPaused;
int fontPrintWrapu(int x, int y, unsigned short *text, int w, int a, int b, int c);
void scriptActivatePostAction(void);
void msgHudSetPlayerBusy(char p, char busy);

extern int playerGoldx[4];              // where each player's gold counter is on the screen
extern int playerGoldy[4];
extern int playerGoldIconx[4];          // where each player's gold icon is
void commaString(char *s);
void fontColor(unsigned int color, int a, int b);
int fontStringSize(Font *f, char *text, int arg);

#ifndef FAYDARK_PC
extern "C" float sqrtf(float);
#endif

class Savepoint;
extern "C" __SIZE_TYPE__ strlen(const char *s);
// The functions of this unit, in the original's order below.
void hudNetWaitMsgReady(void);
void multiHudAddHelpMessage(int p, unsigned short *title, unsigned short *body, int side);
int hudGetRemappedButtonIcon(int p, int slot);
void HUDInit(void);
void hudFinishGold(void);
void hudAddHelpMessage(int p, unsigned short *titleText, unsigned short *bodyText);
void runGold(void);
int hudGetFadeIconPos(int p, int which);
void msgHudPlayerExit(void);
void hudAssignQuickSpell(int p, int slot, int spell);
void hudRunNoControllers(int n);
void HUDDrawFrame(void);
void hudSmoothRectangle(int x1, int y1, int x2, int y2, int color, int flags);
void hudLetterBox(void);
int hudFadeScreen(int delta);
void hudKick(void);
void hudShowCompass(Point3 where, unsigned short * title);
void hudShowBust(char *tex, unsigned short *name, int cur, int max);
void hudSetInfoMessage(unsigned short *text, int frames, int p, char always);
int hudRunSlider(int x, int y, int w, int h, int layer, unsigned int color, float frac, int *change, int p);
void hudShowMsg(unsigned short *title, unsigned short *body, unsigned short *footer, int alpha, int width, int fixedHeight);
void HUDRunFrame(void);
int hudRunYesNo(unsigned short *text, int width, int who, int x, int y);
void drawNewQuickSpellMenu(int p);
void helpMessageFrame(void);
void hudGivePlayerGold(int p, Point3 at, int amount);
void hudNetLevelWarp(char *level);
void msgHudAssignQuickSpell(int a, int b, int c);
void msgHudRecall(char c);
void hudNetWaitMsgStart();
void msgHudSavePoint(Savepoint *p);
void msgHudAssignSpellBookSpell(int a, int b, int c, long d);
void hudResetFadeScreen(int a);

// Shows `key`'s text as the information message for 300 frames, over any screen.
inline void showNetMessage(const char *key)
{
    ustrcpy(infoMessage, textGetString((char *)key));
    infoMessageTimer = 300;
    infoMessageAlways = 1;
}

void hudNetLevelWarp(char *level)
{
    unsigned char buf[0x50];
    buf[0] = 6;
    strcpy((char *)buf + 1, level);
    netSendMessage(hudMsgHandle, buf, strlen(level) + 2);
}

// Shows `text` at the bottom of the screen for `frames` frames, to player `p` (everyone when -1); `always` shows it even while
// an interface screen is open.
void hudSetInfoMessage(unsigned short *text, int frames, int p, char always)
{
    if (p == -1 || netPlayerIsLocal(p)) {
        if (always || !interfaceOn) {
            ustrcpy(infoMessage, text);
            infoMessageTimer = frames;
            infoMessageAlways = always;
        }
    }
}

// Opens the help window of player `p` with a title and a body text, on `side` of the screen (only on the machine that owns
// the player).
void multiHudAddHelpMessage(int p, unsigned short *title, unsigned short *body, int side)
{
    if (netPlayerIsLocal(p)) {
        coreInterfaceFlare(p);
        multiHelpMessageOn[p] = 1;
        multiTitle[p] = title;
        multiBody[p] = body;
        multiSide[p] = side;
        multiRelease[p] = 0;
    }
}

// How many fading icons of player `p` are showing besides icon `which` (icons 4-6 are not counted while the one they stand
// beside, 1-3, is showing).
int hudGetFadeIconPos(int p, int which)
{
    int count = 0;
    for (int i = 0; i < 7; i++) {
        if (fadeTimer[p][i] == 0)
            continue;
        if (i == 5 && fadeTimer[p][2])
            continue;
        if (i == 4 && fadeTimer[p][1])
            continue;
        if (i == 6 && fadeTimer[p][3])
            continue;
        if (which != i)
            count++;
    }
    return count;
}

static inline bool cameraFollows() { return gameCam->mode == 1; }
// Exact with a third test of a living boss that is certainly true there (0x1c213c: a `b` over nothing); which one it was is not known, here the
// interface is asked for once more.
// Draws the HUD's information message (fading in and out with its timer) and, while a boss is fighting, its name and health meter: a bar whose
// width is the health's share (fading out after the death), under the meter texture (the Japanese one has its own, wider texture).
void helpfulMessagesDraw(void)
{
    static int messageAlpha = 0;
    static char bossInitFlag = 0;
    static short lastBossHealth;
    if (infoMessageTimer > 0 && (!hudNoDraw || infoMessageAlways)) {
        if (infoMessageTimer < 0x20)
            messageAlpha = infoMessageTimer * 4;
        else
            messageAlpha += 3;
        if (messageAlpha > 0x80)
            messageAlpha = 0x80;
        fontStart(defaultFont, infoMessageAlways ? 7 : 6, (messageAlpha << 24) | 0x1E6464, -1);
        fontPrintCenteredu(0x140, 0x4E, infoMessage, 1000000);
        fontEnd();
        int left = 300;
        int size = fontStringSizeu(defaultFont, infoMessage, 1000000);
        int w = size < left ? left : size;
        textureSmoothBorder(300 - w / 2, 0x4C, w + 0x28, 0x20, infoMessageAlways ? 7 : 6, (messageAlpha / 2) << 24, 0, 0, 0);
    }
    if (!hudNoDraw && !interfaceOn && cameraFollows()) {
        if (bossMeterCurrent > bossMeterMax)
            bossMeterMax = bossMeterCurrent;
        if ((bossMeterCurrent > 0 && bossMeterMax > 0 && !interfaceOn) || bossMeterAlpha > 0) {
            if (bossMeterCurrent <= 0) {
                bossMeterAlpha -= 3;
                bossMeterCurrent = 0;
            }
            fontStart(smallFont, 5, (bossMeterAlpha << 24) | 0x464646, -1);
            fontPrintCenteredu(0x140, 0x198, textGetString(bossMeterName), 1000000);
            fontEnd();
            float share = (float)bossMeterCurrent / (float)bossMeterMax;
            int bar = (int)(share * 203.0f);
            int left = 0xDA;
            if (language == 3 || language == 4) {
                left = 0xA2;
                bar = (int)(share * 315.0f);
            }
            if (bossInitFlag) {
                if (bossMeterCurrent < lastBossHealth)
                    rectangleDraw(left, 0x19E, left + bar, 0x1AD, 5, (bossMeterAlpha << 24) | 0x808080);
                else
                    rectangleDraw(left, 0x19E, left + bar, 0x1AD, 5, (bossMeterAlpha << 24) | 0x181850);
            } else {
                bossMeterAlpha = 0x4E;
                rectangleDraw(left, 0x19E, left + bar, 0x1AD, 5, 0x4E181850);
            }
            static ResourceMap bossMeterTex("hud.lmp", "bossmeter.tex");
            static ResourceMap bossMeterTexPal("hud.lmp", "bossmeter_pal.tex");
            if (language == 3 || language == 4)
                textureDrawColor((_texture *)bossMeterTexPal.get(), 0x9E, 0x199, 6, 0x80808080);
            else
                textureDrawColor((_texture *)bossMeterTex.get(), 0xD1, 0x199, 6, 0x80808080);
            bossInitFlag = 1;
            lastBossHealth = bossMeterCurrent;
        } else {
            bossInitFlag = 0;
        }
    }
}

// Opens the help window with a title and a body text for player `p` (everyone when -1): in a network game only when a local
// player is alive to answer, and that player is told to stay busy. A sound plays.
void hudAddHelpMessage(int p, unsigned short *titleText, unsigned short *bodyText)
{
    int show = 0;
    if (p == -1 || netPlayerIsLocal(p)) {
        if (netNetworkMode) {
            for (int i = 0; i < nmPlayersAlive; i++) {
                if (netPlayerIsLocal(playersAlive[i])) {
                    msgHudSetPlayerBusy(playersAlive[i], 1);
                    show = 1;
                    break;
                }
            }
        } else {
            show = 1;
        }
        if (show) {
            soundMakeSequenceUnpausable(
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "butn_message.anm"), 0, 1.0f));
            coreInterfaceFlare(0);
            helpMessageOn = 1;
            title = titleText;
            body = bodyText;
            controlPaused = 0x5A;
        }
    }
}

// The button picture, which the front end has in its own lump.
inline _texture *buttonTexture()
{
    if (frontEndRunning)
        return (_texture *)lumpFindResource("frontend.lmp", "button.tex");
    return (_texture *)lumpFindResource("hud.lmp", "button.tex");
}

// Asks `text` with a yes and a no button in a box under it (the title lines print the box's height: `y` is the box's top
// offset, `x` its centre offset, `width` how much wider than 400 it is); player `who` (-1: any local player) moves between the
// two with left/right and answers with the accept button. Returns 0 while open, 1 for yes, 2 for no.
int hudRunYesNo(unsigned short *text, int width, int who, int x, int y)
{
    int yesX = x + 0xD7;
    int noX = x + 0x151;
    int p = who < 0 ? 0 : who;
    int boxW = width + 0x190;
    int top = y + 0x96;
    Font *font = frontEndRunning ? (Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt") : mediumFont;
    fontStart(font, 7, colorScale(0x801E6464, coreInterfaceBrightness[p]), -1);
    int lines = fontPrintWrapCenteredu(x + 0x140, top, text, boxW, -100, 0x244, 0x15) + 0x30;
    if (yesNoPos[p] == 1)
        fontColor(colorScale(0x801E6464, coreInterfaceBrightness[p] * 1.4f), -1, 0);
    fontPrintCenteredu(yesX + 0x28, top + lines - 0x20, textGetString("yes"), 1000000);
    if (yesNoPos[p] == 0)
        fontColor(colorScale(0x801E6464, coreInterfaceBrightness[p] * 1.4f), -1, 0);
    else
        fontColor(colorScale(0x801E6464, coreInterfaceBrightness[p]), -1, 0);
    fontPrintCenteredu(noX + 0x28, top + lines - 0x20, textGetString("no"), 1000000);
    fontEnd();
    int c = yesNoPos[p] != 1 ? 0x80 : 0xC8;
    textureDrawColor(buttonTexture(), yesX, top + lines - 0x25, 7,
            colorScale(0x80000000 | (c | ((c << 16) | (c << 8))), coreInterfaceBrightness[p]));
    int c2 = yesNoPos[p] != 0 ? 0x80 : 0xC8;
    textureDrawColor(buttonTexture(), noX, top + lines - 0x25, 7,
            colorScale(0x80000000 | (c2 | ((c2 << 16) | (c2 << 8))), coreInterfaceBrightness[p]));
    textureDrawBorder(x - boxW / 2 + 0x138, top - 8, boxW + 0x10, lines + 0x10, 7,
            colorScale(0x80808080, coreInterfaceBrightness[p]), (char *)(frontEndRunning ? "frontend.lmp" : 0), 0, 0);
    if (activeDelay[p] > 0) {
        activeDelay[p]--;
        return 0;
    }
    int pressed = 0;
    if (who == -1) {
        for (int i = 0; i < nmPlayers; i++) {
            if (netPlayerIsLocal(i))
                pressed |= pad[i].pressed;
        }
    } else
        pressed = pad[who].pressed;
    if (pressed & 0x802000) {
        if (yesNoPos[p] == 1) {
            yesNoPos[p] = 0;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_browse.anm"), 0, 1.0f);
        }
    }
    if (pressed & 0x408000) {
        if (yesNoPos[p] == 0) {
            yesNoPos[p] = 1;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_browse.anm"), 0, 1.0f);
        }
    }
    if (pressed & (padAcceptButton | 0x80)) {
        int answer = yesNoPos[p] + 1;
        yesNoPos[p] = 0;
        activeDelay[p] = 3;
        coreInterfaceFlare(p);
        return answer;
    }
    return 0;
}

// Tells the player(s) a controller was pulled out: the first n pads (only pad 0 on the network, and the character-select
// count on "kelsel2") are checked and the last silent one is named in a message box.
void hudRunNoControllers(int n)
{
    if (powerOffMode)
        return;
    if (!strcmp(&levelName[0x51], "kelsel2"))
        n = playerSelectCount;
    // netlobby.h declares the four pads as one PadInfo
    int out = -1;
    if (netNetworkMode) {
        if (pad[0].timeout == 0)
            out = 0;
    } else {
        for (int i = 0; i < n; i++) {
            if (pad[i].timeout == 0)
                out = i;
        }
    }
    if (out >= 0) {
        unsigned short text[0x190];
        usprintf(text, textGetString("controllerOutMsg"), (float)TEXT_ARGUMENT(pad[out].name), 0, 0, 0, 0, 0, 0, 0);
        Font *font = frontEndRunning ? (Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt") : mediumFont;
        fontStart(font, 7, 0x801E6464, -1);
        int lines = fontPrintWrapCenteredu(0x140, 0xC8, text, 0x190, -0x64, 0x244, 0x15);
        fontEnd();
        textureDrawBorder(0x70, 0xC0, 0x1A0, lines + 0x15, 7, 0x80808080, (char *)(frontEndRunning ? "frontend.lmp" : 0), 0, 0);
        hudNoController = 1;
    } else
        hudNoController = 0;
}

// Draws a slider at (x, y) of width w and height h, its knob a fraction of
// the way along, and reads the pad `p` (-1 for none): left (0x408000) sets *change to -1, right (0x802000) to 1 (right wins); returns *change.
int hudRunSlider(int x, int y, int w, int h, int layer, unsigned int color, float frac, int *change, int p)
{
    int wide = 4;           // the knob goes that far to both sides; its shadow stands one pixel to the right and below
    int k = 10;
    int left = x + k;
    int knob = (int)((w - 20) * frac);
    int half = h / 2;
    int mid = y + half;
    int kx = left + knob;
    k += knob;
    half += 12;
    int right = x + wide;
    right += k;
    rectangleDraw(kx - wide, mid - 12, right, mid + 12, layer, 0x80606060);
    right = x + 1;
    right += k;
    right += wide;
    rectangleDraw(kx - wide + 1, mid - 11, right, y + half + 1, layer, 0x40000000);
    rectangleDraw(left, mid - 1, x + w - 10, mid + 1, layer, (color >> 24) << 24);
    rectangleDraw(x, y, x + w, y + h, layer, color);
    *change = 0;
    // netlobby.h declares the four pads as one PadInfo
    if (p != -1) {
        if (pad[p].repeat & 0x408000)
            *change = -1;
        if (pad[p].repeat & 0x802000)
            *change = 1;
    }
    return *change;
}

void HUDRunFrame(void)
{
    int p;
    int q;
    int i;

    runGold();
    if (!hudNoDraw && !coreLoading && infoMessageTimer > 0) {
        infoMessageTimer--;
        if (nmPlayers == 4 && !netNetworkMode)
            hudBustCovered = 1;
    }
    struct pad *pads = (struct pad *)&pad;
    for (p = 0; p < nmPlayers; p++) {
        if (!(netLocalPad[p].pressed & 0x100))
            continue;
        if (netLocalPad[p].buttons & 0x80)
            continue;
        if (interfaceOn)
            continue;
        if (gameIsPaused())
            continue;
        if (!cameraFollows())
            continue;
        if (cutMode)
            continue;
        if (hudNetWaiting)
            continue;
        Creature *c = player[p].creature;
        if (c && ((Player *)c)->vehicle)
            continue;
        if (jumpGateJumping())
            continue;
        if (engineTaskActive("jumpgate"))
            continue;
        if (recallOn)
            continue;
        c = player[p].creature;
        if (!c)
            continue;
        if (c->flags & 0x400000)
            continue;
        if (!(c->flags & 8) && player[p].hp > 0.0f) {
            if (player[p].level > player[p].takenLevel) {
                inventoryStart(p, 1);
                levelUpFade[p] = 0;
            } else {
                inventoryStart(p, 0);
            }
        }
        for (q = 0; q < nmPlayers; q++) {
            if (player[q].pages[0].used > 0)
                scriptStart("*inventoryOnNotify");
        }
    }
    if (MC_Debug && (pads[0].pressed & 0x4000)) {
        if (pads[0].buttons & 8) {
            player[0].gold = 1500000;
            for (i = 0; i < nmPlayers; i++)
                givePlayerExperience(i, 20000);
        }
    }
    if (drawBustOn)
        drawBustOn--;
    if (drawCompassOn)
        drawCompassOn--;
}

// The HUD of the frame: gold, every player's HUD, the help windows, the bust and compass, the camera hint of dead
// players and the "no controller" message; and, in a network game with trouble, the lost-connection icon and the messages that
// end the game when the connection is gone for good.
void HUDDrawFrame(void)
{
    drawGold();
    for (int i = 0; i < nmPlayers; i++)
        runHUD(i);
    helpfulMessagesDraw();
    drawBust();
    drawCompass();
    doNetCamToggle();
    if (!coreLoading && !cutMode)
        hudRunNoControllers(nmPlayers);
    if (netNetworkMode && netTrouble) {
        if (drawFrameNm & 0x20) {
            _texture *tex = (_texture *)lumpFindResource("hud.lmp", "noconnect.tex");
            textureDrawColor(tex, 0x140 - tex->width / 2, 0xE0 - tex->height / 2, 7, 0x80808080);
        }
        if (netTrouble > 0x4B0)
            showNetMessage("netMessageLostConnection");
        if (netKickedOut)
            showNetMessage("netMessageKickedOut");
        if (!netPlayerIsConnected(0))
            showNetMessage("netMessageHostGone");
        if (netTrouble > 0x708 || (netTrouble > 0x258 && (netKickedOut || !netPlayerIsConnected(0)))) {
            gameNetKick(0);
            gameBailFromGameLoop = 1;
        }
    }
}

// Starts the HUD: its run and draw tasks, and the gem textures of the four players.
void HUDInit(void)
{
    engineAddTask(HUDRunFrame, 0x32, "HUD Run", 0);
    engineAddTask(HUDDrawFrame, 0x33, "HUD Draw", 1);
    crystalTex[0] = (_texture *)lumpFindResource("hud.lmp", "playerred.tex");
    crystalTex[1] = (_texture *)lumpFindResource("hud.lmp", "playergreen.tex");
    crystalTex[2] = (_texture *)lumpFindResource("hud.lmp", "playeryellow.tex");
    crystalTex[3] = (_texture *)lumpFindResource("hud.lmp", "playerblue.tex");
    bustAlpha = 1.0f;
    hudBustCovered = 0;
    hudNetWaiting = 0;
}

inline void normalize(Point3 &a)
{
    float s = 1.0f / sqrtf(dot(a, a));
    a.x *= s;
    a.y *= s;
    a.z *= s;
}

// Gives player `p` gold dropped at `at`: in the first free slot of goldNumber a number starts at the drop's place on the
// screen and flies to the player's counter (a sideways kick of random strength gives it a curve); with no free slot, or a drop
// off the screen, the gold is added at once (the flag marks the off-screen drop). The slot is read through its first 0x18
// bytes as a position (0x00) and a velocity (0x0C), which hud.h still has as padding.
void hudGivePlayerGold(int p, Point3 at, int amount)
{
    int i;
    for (i = 0; i < 8; i++) {
        if (!goldNumber[i].amount)
            break;
    }
    if (i == 8) {
        player[p].gold += amount;
        return;
    }
    goldNumber[i].amount = amount;
    goldNumber[i].player = p;
    goldNumber[i].frame = frameNm;
    goldNumber[i].flag21 = 0;
    Point3 screen;
    float w = matTransform(&screen, &worldViewMatrix, &at);
    if (w < 20.0f || fabsf(screen.x) > w * 700.0f || fabsf(screen.y) > w * 300.0f)
        goldNumber[i].flag21 = 1;
    screen *= 1.0f / w;
    screen.x *= 0.5f;
    goldNumber[i].pos = screen + Point3(320.0f, 240.0f, 0.0f);
    goldNumber[i].pos.z = 0.0f;
    Point3 goal((float)playerGoldx[p], (float)playerGoldy[p], 0.0f);
    Point3 dir = goal - goldNumber[i].pos;
    normalize(dir);
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float kick = ((float)(int)(eRandState >> 16) * (1.0f / 65536.0f) - 0.5f) * 9.0f;
    goldNumber[i].vel.x = dir.y * kick;
    goldNumber[i].vel.y = -dir.x * kick;
    goldNumber[i].vel.z = 0.0f;
}

// Pays the gold numbers that are still flying and everything still counting up, at once, and clears the gold effects.
void hudFinishGold(void)
{
    for (int i = 0; i < 8; i++) {
        if (goldNumber[i].amount) {
            int amount = goldNumber[i].amount;
            goldNumber[i].amount = 0;
            player[(int)goldNumber[i].player].gold += amount;
        }
    }
    for (int p = 0; p < 4; p++) {
        if (countUp[p] > 0) {
            int amount = countUp[p];
            countUp[p] = 0;
            player[p].gold += amount;
        }
    }
    for (int p = 0; p < 4; p++) {
        playerGettinIt[p] = 0;
        goldAlpha[p] = 0;
    }
}

// An opacity is 0x80 at most.
inline int capAlpha(int alpha) { return alpha > 0x80 ? 0x80 : alpha; }

// Draws the gold of the screen: every gold number in flight (a flying number is pulled toward its
// player's counter with a drag on its speed and fades after 43 frames), then each local player's gold, with commas, at its
// counter (right-aligned for the right-hand players) while it is showing, and the coin icon under it.
void drawGold(void)
{
    if (gameNoDraw || hudNoDraw)
        return;
    fontStart(defaultFont, 6, 0x804080E4, -1);
    for (int i = 0; i < 8; i++) {
        if (netPlayerIsLocal(goldNumber[i].player) && goldNumber[i].amount) {
            char text[0x50];
            playerGettinIt[(int)goldNumber[i].player] = 0x3C;
            sprintf(text, "%d", goldNumber[i].amount);
            goldNumber[i].pos += goldNumber[i].vel;
            Point3 goal((float)playerGoldx[(int)goldNumber[i].player], (float)playerGoldy[(int)goldNumber[i].player], 0.0f);
            goldNumber[i].vel += (goal - goldNumber[i].pos) * 0.006366f;
            goldNumber[i].vel -= goldNumber[i].vel * 0.0877659f;
            int v = 0x80 - (frameNm - goldNumber[i].frame) * 3;
            int alpha = capAlpha(v);
            alpha = alpha < 0 ? 0 : alpha;
            fontColor((alpha << 24) | 0x4080E4, -1, 0);
            fontPrint((int)goldNumber[i].pos.x, (int)goldNumber[i].pos.y, text, 100000);
        }
    }
    for (int p = 0; p < 4; p++) {
        if (!netPlayerIsLocal(p))
            continue;
        if (playerGettinIt[p]) {
            playerGettinIt[p]--;
            if (goldAlpha[p] < 0x80)
                goldAlpha[p] += 4;
        } else if (goldAlpha[p] > 0) {
            goldAlpha[p] -= 4;
        }
        if (goldAlpha[p] <= 0)
            continue;
        char text[0x50];
        fontColor((goldAlpha[p] << 24) | 0x4080E4, -1, 0);
        sprintf(text, "%d", player[p].gold);
        commaString(text);
        if (p == 1 || p == 3)
            fontPrint(playerGoldx[p] - fontStringSize(defaultFont, text, 100000), playerGoldy[p], text, 100000);
        else
            fontPrint(playerGoldx[p], playerGoldy[p], text, 100000);
    }
    fontEnd();
    for (int p = 0; p < 4; p++) {
        if (goldAlpha[p] > 0)
            textureDrawColor((_texture *)lumpFindResource("hud.lmp", "gold03.tex"), playerGoldIconx[p],
                playerGoldy[p] - 10, 6, (goldAlpha[p] << 24) | 0x808080);
    }
}

// Moves the gold: a number that has flown for 43 frames is added to its player's counter-up, and every counter-up pays an
// eighth of what is left into the player's gold each frame.
void runGold(void)
{
    for (int i = 0; i < 8; i++) {
        if (goldNumber[i].amount && (frameNm - goldNumber[i].frame) * 3 >= 0x80) {
            countUp[(int)goldNumber[i].player] += goldNumber[i].amount;
            goldNumber[i].amount = 0;
        }
    }
    for (int p = 0; p < 4; p++) {
        if (countUp[p] > 0) {
            int step = (countUp[p] + 7) >> 3;
            player[p].gold += step;
            countUp[p] -= step;
        }
    }
}

// Runs the help windows: the one for everybody (`helpMessageOn`, which pauses the game on a local game and is closed by the
// accept button of any pad once the window has been up for a moment) drawn in the middle with its title, its body and a hint
// to press the accept button that fades in, or the per-player ones (`multiHelpMessageOn`) drawn on the side of the screen of
// their player, closed by a new press of the accept button of that player.
void helpMessageFrame(void)
{
    if (controlPaused > 0)
        controlPaused--;
    if (helpMessageOn) {
        if (!netNetworkMode)
        { gamePause = 1;
            particlesPaused = 1; }
        if (GLISTSIZE - ((unsigned long long *)glistp - gstart) >= 0xBB8) {
            fontStart(mediumFont, 6, colorScale(0x8028444E, coreInterfaceBrightness[0]), -1);
            if (title)
                fontPrintCenteredu(0x144, 0x64, title, 1000000);
            fontColor(colorScale(0x80464646, coreInterfaceBrightness[0]), -1, 0);
            int lines = 0;
            if (body)
                lines = fontPrintWrapu(0x84, 0x82, body, 0x194, 0, 0x1C0, 0x15);
            char text[0x10];
            sprintf(text, "%c", padAcceptButtonFontChar);
            int w = fontStringSizeu(mediumFont, textGetString("Affirmation"), 1000000);
            int alpha = 0x80 - controlPaused * 10;
            if (alpha < 0)
                alpha = 0;
            if (alpha > 0x80)
                alpha = 0x80;
            fontColor(colorScale((alpha << 24) | 0x464646, coreInterfaceBrightness[0]), -1, 0);
            int x = 0x144 - w / 2;
            fontPrint(x - 0x19, lines + 0x8B, text, 100000);
            fontPrintu(x, lines + 0x8B, textGetString("Affirmation"), 1000000);
            fontEnd();
            textureDrawBorder(0x74, 0x5E, 0x1A0, lines + 0x4C, 6, colorScale(0x80808080, coreInterfaceBrightness[0]), 0, 0, 0);
            rectangleDraw(0x7C, 0x66, 0x21C, lines + 0xB9, 6, 0x3F000000);
        }
        if (controlPaused)
            return;
        for (int i = 0; i < nmPlayers; i++) {
            if (netLocalPad[i].pressed & padAcceptButton) {
                helpMessageOn = 0;
                gameControlPaused = 0x3C;
                if (!netNetworkMode)
                    scriptActivatePostAction();
                gamePause = interfaceOn ? gamePause : 0;
                controlPaused = 0x3C;
                particlesPaused = 0;
                for (int j = 0; j < nmPlayersAlive; j++) {
                    if (netPlayerIsLocal(playersAlive[j]))
                        msgHudSetPlayerBusy(playersAlive[j], 0);
                }
            }
        }
        return;
    }
    for (int i = 0; i < nmPlayers; i++) {
        if (!multiHelpMessageOn[i])
            continue;
        int x = multiSide[i] * 320;
        char text[0x10];
        fontStart(mediumFont, 6, colorScale(0x8028444E, coreInterfaceBrightness[i]), -1);
        fontPrintCenteredu(x + 0xA0, 0x64, multiTitle[i], 1000000);
        fontColor(colorScale(0x80464646, coreInterfaceBrightness[i]), -1, 0);
        int lines = fontPrintWrapu(x + 0x24, 0x82, multiBody[i], 0x100, 0, 0x1C0, 0x15);
        sprintf(text, "%c", padAcceptButtonFontChar);
        fontPrint(x + 0x87, lines + 0x87, text, 100000);
        fontPrintu(x + 0xA0, lines + 0x87, textGetString("Affirmation"), 1000000);
        fontEnd();
        textureDrawBorder(x + 0x1A, 0x5E, 0x10C, lines + 0x4C, 6, colorScale(0x80808080, coreInterfaceBrightness[i]), 0, 0, 0);
        rectangleDraw(x + 0x22, 0x66, x + 0x12E, lines + 0xB2, 6, 0x3F000000);
        if (!(pad[i].buttons & padAcceptButton))
            multiRelease[i] = 1;
        if (multiRelease[i] && (pad[i].pressed & padAcceptButton)) {
            gameControlPaused = 0x3C;
            multiHelpMessageOn[i] = 0;
            scriptActivatePostAction();
        }
    }
}

void msgHudAssignQuickSpell(int a, int b, int c)
{
    unsigned char buf[0x190];
    buf[0] = 0;
    buf[1] = a;
    buf[2] = b;
    buf[3] = c;
    netSendMessage(hudMsgHandle, buf, 4);
}

// Tells the other machines that player `p` is (or is no longer) busy in a menu.
void msgHudSetPlayerBusy(char p, char busy)
{
    unsigned char buf[0x190];
    if (netNetworkMode) {
        unsigned char *w = buf;
        *w++ = 2;
        *w++ = p;
        *w++ = busy;
        scePrintf("MSG SEND:  Set player %d to busy=%d\n", p, busy);
        netSendMessage(hudMsgHandle, buf, w - buf);
    }
}

void msgHudRecall(char c)
{
    unsigned char buf[0x190];
    buf[0] = 3;
    buf[1] = c;
    netSendMessage(hudMsgHandle, buf, 2);
}

void msgHudSavePoint(Savepoint *p)
{
    unsigned char buf[0x190];
    buf[0] = 4;
    buf[1] = 4;
    buf[2] = 4;
    buf[3] = 4;
    *(FILE_POINTER(Savepoint) *)(buf + 4) = p;     // PC64: dataBlock, where it is, must lie in the block at gameMemory
    netSendMessage(hudMsgHandle, buf, 8);
}

// Tells the other machines that the local player is leaving: the number of the first local player.
void msgHudPlayerExit(void)
{
    unsigned char buf[0x190];
    if (netNetworkMode && nmPlayers >= 2) {
        unsigned char *w = buf;
        int p = 0;
        while (p < nmPlayers && !netPlayerIsLocal(p))
            p++;
        *w++ = 5;
        *w++ = p;
        netSendMessage(hudMsgHandle, buf, w - buf);
    }
}

// Binds the quick-spell button `slot` (0 or 1) of player `p` to `spell`; when the other button already holds that spell the
// two swap.
void hudAssignQuickSpell(int p, int slot, int spell)
{
    PlayerGold *g = &player[p];
    if (netPlayerIsLocal(p))
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_spell_assign.anm"), 0, 1.0f);
    if (slot == 0) {
        if (g->f5C1D == spell)
            g->f5C1D = g->f5C1C;
        g->f5C1C = spell;
    } else {
        if (g->f5C1C == spell)
            g->f5C1C = g->f5C1D;
        g->f5C1D = spell;
    }
}

void msgHudAssignSpellBookSpell(int a, int b, int c, long d)
{
    unsigned char buf[0x190];
    buf[0] = 1;
    buf[1] = a;
    buf[2] = b;
    buf[3] = 0;
    *(int *)(buf + 4) = c;
    *(long *)(buf + 8) = d;
    netSendMessage(hudMsgHandle, buf, 16);
}

extern const char D_0046A8E8[];         // "EmptySpellSlot": retail uses the text of drawNewestQuickSpellMenu, which was in the same file

// Draws player p's quick spell menu: the three rows (the melee/ranged tag, then the two quick spells, with the buttons that cast them) under a highlight
// whose alpha fades in while the menu is being used, scrolls the selected spell with the quick-spell step and draws a "?" while
// the menu is not set up.
void drawNewQuickSpellMenu(int p)
{
    static int menuAlpha[2];
    const int x1[4] = {0, 0x237, 0x8F, 0x135};
    const int x2[4] = {0, 0x13C, -1, 0xA2};
    struct pad *pd = &pad[p];
    PlayerGold *g = &player[p];
    InventoryState *s = &quickSpellMenu[p];
    int rows = 3;
    int moved = s->move == 0;
    int baseX = x1[p];
    int row = s->row - 1;
    row = row < 0 ? 0 : row;
    if (!gameControlPaused && !DLG_Active() && cameraFollows() && !gamePause && !engineTaskActive("jumpgate") &&
        !MC_Busy()) {
        if (s->row == 0)
            ((Player *)g->creature)->playerNewQuickToggle(pd);
        else
            ((Player *)g->creature)->playerNewQuickSpellToggle(pd);
        updateCursor(p, 0, rows, 0, 0x14, (screenStruct *)s, 0);
    }
    if (s->move)
        moved++;
    if (moved == 2)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "butn_spell_scroll.anm"), 0, 1.0f);
    int dx = 0;
    if (p == 1)
        dx = -0x5E;
    if (menuAlpha[p] > 0) {
        rectangleDraw(baseX + dx + 0x13, s->rowY + 0x4A, baseX + dx + 0x8C, s->rowY + 0x5C, 1, ((menuAlpha[p] / 2) << 24) | 0x808080);
    }
    for (int i = 0; i < rows; i++) {
        char text[0x20];
        fontStart(smallFont, 3, (menuAlpha[p] << 24) | 0x323C3C, -1);
        int slot = g->quickSpell[row];
        bool filled = g->skillSlots[slot].skill != -1;
        unsigned short *label;
        if (i > 0) {
            if (!filled) {
                label = textGetString((char *)D_0046A8E8);
            } else {
                sprintf(text, "%s", g->skillSlots[slot].name);
                strcat(text, "_name");
                label = textGetString(text);
            }
        } else if (g->weaponSet) {
            label = textGetString("RangedTag");
        } else {
            label = textGetString("MeleeTag");
        }
        if (p) {
            int w = fontStringSizeu(defaultFont, textGetString(text), 1000000);
            fontPrintu(x2[p] - w + 0xFC, i * 0x15 + 0x46, label, 1000000);
        } else {
            int w = fontStringSizeu(smallFont, textGetString(text), 1000000);
            fontPrintu(0x32, i * 0x15 + 0x46, label, 1000000);
            if (i > 0 && filled) {
                PlayerGold::SkillSlot *k = &g->skillSlots[g->quickSpell[row]];
                if ((signed char)k->kind == 4)
                    sprintf(text, "%c%c%c%c", hudGetButtonIcon(k->f50[0]), hudGetButtonIcon(k->f50[1]),
                            hudGetButtonIcon(k->f50[2]), hudGetButtonIcon(k->f50[3]));
                else
                    sprintf(text, "%c", 0x7B);
                fontPrint(p * 280 + w + 0x34, i * 0x15 + 0x46, text, 100000);
            }
        }
        fontEnd();
    }
    if (!gameControlPaused && !DLG_Active() && cameraFollows() && !gamePause) {
        if ((pd->pressed & spellButtonUp[p]) || (pd->pressed & spellButtonDown[p]) || (pd->pressed & 0x5000)) {
            if (g->quickSpellShown == 0.0f)
                menuAlpha[p] = 0;
            g->quickSpellFade = 4;
            g->quickSpellShown = 300.0f;
        }
    }
    if (g->quickSpellStep == -1 || g->quickSpellStep == 1) {
        if (menuAlpha[p] == 0x80) {
            if (g->quickSpellStep == -1) {
                if (--g->quickSpell[row] < 0)
                    g->quickSpell[row] = 0xE;
            } else if (g->quickSpellStep == 1) {
                if (++g->quickSpell[row] >= 0xF)
                    g->quickSpell[row] = 0;
            }
            g->quickSpellScroll += g->quickSpellStep;
            g->quickSpellStep = 0;
        }
    } else
        g->quickSpellStep = 0;
    if (g->quickSpellShown == 0.0f)
        g->quickSpellFade = -1;
    float t = g->quickSpellShown;
    menuAlpha[p] += g->quickSpellFade * 4;
    g->quickSpellShown = t - 1.0f;
    if (menuAlpha[p] > 0x80)
        menuAlpha[p] = 0x80;
    else if (menuAlpha[p] < 0)
        menuAlpha[p] = 0;
    if (g->f5C16 == 0) {
        fontStart(smallFont, 6, (menuAlpha[p] << 24) | 0x404040, -1);
        fontPrint(baseX + 0x14, 0x5B, "?", 100000);
        fontEnd();
    }
}

int hudGetButtonIcon(int button)
{
    if (button == 0x10)
        return 0x7C;
    if (button == 0x20)
        return 0x7B;
    if (button == 0x40)
        return 0x7E;
    if (button == 0x80)
        return 0x7D;
    return 0;
}

// The icon (0x7B + index) of the pad button player `p` has bound to the action `slot` of the button set (0 when it is not one
// of the twelve pad buttons).
int hudGetRemappedButtonIcon(int p, int slot)
{
    int buttons[12] = {0x20, 0x10, 0x80, 0x40, 0x8000, 0x2000, 0x1000, 0x4000, 4, 1, 8, 2};
    int bound = ((int *)&MC_GameConfig.buttons[p])[slot];       // the button sets by slot number, in the order of ButtonSet
    for (int i = 0; i < 12; i++) {
        if (buttons[i] == bound)
            return i + 0x7B;
    }
    return 0;
}

// Draws a filled rectangle with rounded sides: one row at a time, each row pulled in from both sides by a power of how far it
// is from the middle (0 at the middle, 12.35 at the top and bottom).
void hudSmoothRectangle(int x1, int y1, int x2, int y2, int color, int flags)
{
    int width = x2 - x1;
    int height = y2 - y1;
    int half = height / 2;
    for (int i = 0; i < height; i++) {
        float t = (float)(i - half) / (float)half;
        if (t < -1.0f)
            t = -1.0f;
        if (t > 1.0f)
            t = 1.0f;
        int d = (int)(powf(fabsf(t), 3.358858824f) * 12.34985352f);
        int inner = width - d * 2;
        rectangleDraw(x1 + d, y1 + i, x1 + d + inner, y1 + i + 1, color, flags);
    }
}

// Draws the black bars of the cutscene letter box, top and bottom.
void hudLetterBox(void)
{
    rectangleDraw(0, 0, 0x280, 0x3A, 7, 0x80000000);
    rectangleDraw(0, 0x186, 0x280, engineScreenSlide * 2 + 0x1C0, 7, 0x80000000);
}

void hudResetFadeScreen(int a)
{
    if (a == 0)
        fadeDownVal = 0;
    else
        fadeDownVal = 128;
}

// Moves the fade value (0-128) by `delta` and darkens the whole screen by it; returns the new value. (The clamped value is
// stored in both arms: with one store after the `if`, GCC turns the clamp into a conditional move.)
int hudFadeScreen(int delta)
{
    int v = fadeDownVal;
    v += delta;
    if (v < 0) {
        fadeDownVal = 0;
        v = 0;
    } else {
        if (v > 0x80) {
            v = 0x80;
            fadeDownVal = v;
        } else {
            fadeDownVal = v;
        }
    }
    rectangleDraw(0, 0, 0x280, 0x1C0, 6, v << 24);
    return fadeDownVal;
}

void hudShowCompass(Point3 where, unsigned short *title)
{
    if (!hudNoDraw && !interfaceOn && cameraFollows() && !coreLoadingScreenRunning && !gameNoDraw) {
        drawCompassOn = 5;
        ustrcpy(drawCompassTitle, title);
        drawCompassPoint = where;
    }
}

// Puts a character's bust on screen for a few frames: its picture, its name and a counter (`cur` of `max`).
void hudShowBust(char *tex, unsigned short *name, int cur, int max)
{
    if (hudNoDraw)
        return;
    if (interfaceOn)
        return;
    if (!cameraFollows())
        return;
    if (coreLoadingScreenRunning)
        return;
    if (gameNoDraw)
        return;
    drawBustOn = 5;
    strcpy(drawBustTexName, tex);
    ustrcpy(drawBustTitle, name);
    drawBustCur = cur;
    drawBustMax = max;
}

void hudNetWaitMsgStart()
{
    unsigned char buf[0x100];
    buf[0] = 0;
    netSendMessage(netWaitMsgHandler, buf, 1);
}

// Tells the others that this machine is ready (the number of the first local player).
void hudNetWaitMsgReady(void)
{
    unsigned char buf[0x100];
    unsigned char *w = buf;
    int p = 0;
    while (p < nmPlayers && !netPlayerIsLocal(p))
        p++;
    *w++ = 1;
    *w++ = p;
    netSendMessage(netWaitMsgHandler, buf, w - buf);
}

// Closes the help and yes/no windows of every player (a kicked player).
void hudKick(void)
{
    for (int i = 0; i < nmPlayers; i++) {
        multiHelpMessageOn[i] = 0;
        multiRelease[i] = 1;
        yesNoPos[i] = 0;
        activeDelay[i] = 3;
    }
    helpMessageOn = 0;
}

// Shows a message box in the middle of the screen: a title, a body text (centred under it, or in the middle of a box of fixed
// height) and a footer, the box sized to the texts (the texts are first printed outside the clip to measure them) and drawn
// with the border texture; `alpha` fades the whole box.
void hudShowMsg(unsigned short *title, unsigned short *body, unsigned short *footer, int alpha, int width, int fixedHeight)
{
    int w = width ? width : 0x208;
    Font *font = frontEndRunning ? (Font *)lumpFindResource("frontend.lmp", "gamefontsmall.fnt") : smallFont;
    unsigned int a = alpha << 24;
    fontStart(font, 6, a | 0x323C3C, -1);
    int titleH;
    if (title && !fixedHeight)
        titleH = fontPrintWrapCenteredu(0x140, 0xD4, title, w - 0x32, 0x64, 0x64, 0x11);
    else
        titleH = 0;
    int bodyH;
    if (body)
        bodyH = fontPrintWrapCenteredu(0x140, 0xD4, body, w - 0x32, 0x64, 0x64, 0x11);
    else
        bodyH = 0;
    int textH = body && !fixedHeight ? bodyH : fixedHeight;
    int h = titleH + textH + 0x55;
    if (!footer)
        h = titleH + textH + 0x44;
    int bottom = h / 2 + 0xBB;
    int top = 0xE1 - h / 2;
    if (title) {
        fontColor(a | 0x1E6464, -1, 0);
        fontPrintWrapCenteredu(0x140, top, title, w - 0x32, -0x64, 0x244, 0x11);
    }
    if (body) {
        fontColor(a | 0x323C3C, -1, 0);
        if (!fixedHeight)
            fontPrintWrapCenteredu(0x140, top + titleH + 0x11, body, w - 0x32, -0x64, 0x244, 0x11);
        else
            fontPrintWrapCenteredu(0x140, 0xD4 - bodyH / 2, body, w - 0x32, -0x64, 0x244, 0x11);
    }
    if (footer) {
        fontColor(a | 0x3C4646, -1, 0);
        fontPrintCenteredu(0x140, bottom, footer, 1000000);
    }
    fontEnd();
    textureDrawBorder(0x140 - w / 2, 0xDC - h / 2, w, h, 6, a | 0x808080, "frontend.lmp", 0, 0);
}

// Draws the compass arrow in front of the camera, turned towards the point the compass shows (twice, the second time without
// the local lights), and its label under it; only for a local player with a body and no dialog open.
void drawCompass(void)
{
    Matrix44 view;
    Matrix34 m;
    Point3 ofs(-0.113998f, 0.156996f, -5.75479f);
    Point3 at;
    if (!localNmPlayersAlive || validLocalPlayer == -1 || !player[validLocalPlayer].creature || DLG_Active() || !drawCompassOn)
        return;
    view = worldViewMatrix;
    matTrans(&view, 0.0f, 0.0f, 0.0f);
    matUntransform(&at, &view, &ofs);
    at += worldCameraPos;
    matIdent(&m);
    matTrans(&m, at.x, at.y, at.z);
    Creature *c = player[validLocalPlayer].creature;
    matRot(&m, 2, (short)(iatan2(c->pos.y - drawCompassPoint.y, c->pos.x - drawCompassPoint.x) - 0x8000));
    modelSetNoZRead();
    _modelHeader *model = (_modelHeader *)lumpFindResource("compass.lmp", "compass.vif");
    _texture *tex = (_texture *)lumpFindResource("compass.lmp", "compass.tex");
    Point3 scale1(0.0f, 0.0f, 1.0f);
    modelDraw(model, tex, 5, scale1, &m, 0, -1, 0, 0);
    modelResetOptionalParams();
    lightDisableVolumetricLighting();
    lightDisableLocalLights();
    _modelHeader *model2 = (_modelHeader *)lumpFindResource("compass.lmp", "compass.vif");
    _texture *tex2 = (_texture *)lumpFindResource("compass.lmp", "compass.tex");
    Point3 scale2(0.0f, 0.0f, 1.0f);
    modelDraw(model2, tex2, 5, scale2, &m, 0, -1, 0, 0);
    modelResetOptionalParams();
    lightResetOptionalParams();
    fontStart(smallFont, 5, 0x632F6159, -1);
    fontPrintWrapCenteredu(0x41, 0x18A, drawCompassTitle, 0x83, -0x64, 0x1F4, 0x12);
    fontEnd();
}

// Draws the portrait of a speaker (or a boss's or a player's bust) at the corner for the number of players: the picture in a
// frame with a title above, then either a meter of how much of `drawBustMax` is `drawBustCur` (its bar animated by the frame
// number) or just the number; the whole thing fades in while uncovered and out while covered.
void drawBust(void)
{
    char text[0x100];
    if (!drawBustOn)
        return;
    if (hudBustCovered)
        bustAlpha -= 0.084449525f;
    else
        bustAlpha += 0.084449525f;
    if (bustAlpha > 1.0f)
        bustAlpha = 1.0f;
    if (bustAlpha < 0.0f)
        bustAlpha = 0.0f;
    if (drawBustCur < 0)
        drawBustCur = 0;
    hudBustCovered = 0;
    int x, y;
    if (nmPlayers == 3) {
        x = 0x15D;
        y = 0x16;
    } else if (nmPlayers >= 3) {
        x = 0x10B;
        y = 0x4B;
    } else {
        x = 0x10B;
        y = 0x17;
    }
    fontStart(smallFont, 6, ((unsigned int)(bustAlpha * 110.0f) << 24) | 0x395F6B, -1);
    if (drawBustMax == -1) {
        fontPrintu(x + 0x18, y + 0x18, drawBustTitle, 1000000);
        fontColor(((unsigned int)(bustAlpha * 128.0f) << 24) | 0x395F6B, -1, 0);
        sprintf(text, "%d", drawBustCur);
        fontPrintCentered(x + 0x2B, y + 2, text, 10000);
    } else {
        fontPrintu(x + 0x1C, y + 0x14, drawBustTitle, 1000000);
    }
    fontEnd();
    _texture *frame = (_texture *)lumpFindResource("bust.lmp", "frame.tex");
    _texture *pic = (_texture *)lumpFindResource("bust.lmp", drawBustTexName);
    int mx, my;
    if (drawBustMax != -1) {
        _texture *meter = (_texture *)lumpFindResource("bust.lmp", "fieldmeter.tex");
        mx = x + 0xC;
        sprintf(text, "bar_yellow0%d.tex", frameNm / 2 % 10);
        my = y + 2;
        _texture *bar = (_texture *)lumpFindResource("bust.lmp", text);
        float fill = (float)drawBustCur / (float)drawBustMax * (float)bar->width;
        int w = (int)(fill >= 0.0f ? fill + 0.5f : fill - 0.5f);
        int bx = mx + 10;
        int by = my + 6;
        textureDrawSuperColor(bar, bx, by, 6, ((unsigned int)(bustAlpha * 128.0f) << 24) | 0x808080, bx, by, bx + w - 2, by + bar->height, 0, 0);
        textureDrawColor(meter, mx, my, 6, ((unsigned int)(bustAlpha * 128.0f) << 24) | 0x808080);
    } else {
        mx = x + 0xB;
        my = y + 1;
        _texture *number = (_texture *)lumpFindResource("bust.lmp", "fieldnumber.tex");
        textureDrawColor(number, mx, my, 6, ((unsigned int)(bustAlpha * 128.0f) << 24) | 0x808080);
    }
    textureDrawColor(pic, x - pic->width / 2, y + frame->height - pic->height - 3, 6,
            ((unsigned int)(bustAlpha * 128.0f) << 24) | 0x808080);
    textureDrawColor(frame, x - frame->width / 2, y, 6, ((unsigned int)(bustAlpha * 128.0f) << 24) | 0x808080);
}

// While every local player is dead, the camera follows another player: draws that player's name and, when there is a choice,
// a hint for the accept button that picks the next one.
void doNetCamToggle(void)
{
    unsigned short text[0x80];
    if (netNetworkMode) {
        int p = 0;
        while (p < nmPlayers && !netPlayerIsLocal(p))
            p++;
        if (player[p].hp == 0.0f && (!player[p].creature || gameDeathTimerSingle[p] == 0)) {
            if (nmPlayersAlive) {
                gameCam->ChangeNetCam(0);
                if (!DLG_Active() && !cutMode) {
                    if (netLocalPad[p].pressed & padAcceptButton)
                        gameCam->ChangeNetCam(1);
                    fontStart(defaultFont, 6, playerGetMarkerColor(gameCam->GetTargetNum(), 0x80), -1);
                    fontPrintCentered(0x140, 0x160, player[gameCam->GetTargetNum()].name, 10000);
                    if (nmPlayersAlive >= 2) {
                        fontColor(0x804D4D4D, -1, 0);
                        usprintf(text, textGetString("netCamToggle"), (float)padAcceptButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
                        fontPrintCenteredu(0x140, 0x174, text, 1000000);
                    }
                    fontEnd();
                }
            }
        }
    }
}
