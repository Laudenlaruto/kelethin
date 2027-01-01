// playerSelectionTask (unit main/playerSelectionStart): one frame of the character selection screen: the camera's walk along the ten characters,
// their looks, the ability points, the name, the change to the next player, and the panel with the texts of each step.
#include "gameobject.h"
#include "net.h"
#include "math3d.h"
#include "select.h"
#include "pad.h"

struct Font;

extern struct pad pad[];
extern Camera *gameCam;
extern Creature *targetObjs[];
extern char *npcLumpName;
extern char playerSelectSoundLump[];
extern signed char playerSelectStartPlayer;
extern signed char playerSelectCount;
extern unsigned short *playerSelectExitMessage;
extern int frameNm;
extern int coreLoading;
extern int selectMode;          // 0 start, 1 character, 2 looks, 3 abilities, 4 name, 5 leave, 6 ask for the next player, 7 and 8 camera moves
extern int newMode;             // the mode after the fade
extern int curPlayer;
extern int requestToExit;
extern int msgAlpha;
extern int msgAlphaDelta;
extern int charDelta;
extern int lockAlpha;
extern float delta;
extern float hermiteTime;
extern float hermDeltaScale;
extern float otherHermiteTime;
extern float headerAlpha;
extern float bodyAlpha;
extern float flareAlpha_00486D3C;
extern float flareDelta_00486D44;
extern float throb;
extern int throbR, throbG, throbB, throbA;
extern signed char curSlider;
extern signed char lastSlider;
extern signed char maxSlider;
extern signed char firstTime_00486D88;
extern unsigned char startExitFade;
extern unsigned char statAllocWarn;
extern unsigned char curStat;
extern int statAllocation;
extern char *statTable[];
extern int abilityTable[][4];
extern signed char hairStyleSetting[];
extern signed char hairColorSetting[];
extern signed char beardSetting[];
extern signed char skinSetting[];
extern int padAcceptButton;
extern int padAcceptButtonFontChar;
extern int padBackButton;
extern int padBackButtonFontChar;
extern unsigned short hudFooterUni[];
extern Font *smallFont;

extern "C" int sprintf(char *, const char *, ...);
extern "C" float sinf(float);
float evalHermite(float t, float p0, float p1, float m0, float m1);
unsigned short *textGetString(char *name);
void ustrcpy(unsigned short *dst, unsigned short *src);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void usprintf(unsigned short *dst, char *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);
int hudRunYesNo(unsigned short *text, int width, int who, int x, int y);
int hudRunSlider(int x, int y, int w, int h, int layer, unsigned int color, float frac, int *change, int p);
int hudFadeScreen(int n);
void hudResetFadeScreen(int n);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float v);
int soundPlaySound(_vagHeader *snd, Point3 *at, float rate, float volume, float delay);
void *lumpFindResource(char *lump, char *name);
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int flags);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd(void);
void fontColor(unsigned int color, int a, int b);
void fontPrintu(int x, int y, unsigned short *text, int color);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
int fontPrintWrapu(int x, int y, unsigned short *text, int w, int a, int b, int c);
int fontPrintWrapCenteredu(int x, int y, unsigned short *text, int w, int a, int b, int c);
int fontStringSizeu(Font *font, unsigned short *s, int max);
void boxDraw(int x1, int y1, int x2, int y2, int layer, unsigned int color, int b);
void textureSmoothBorder(int x, int y, int w, int h, int a, unsigned int color, int b, int c, int d);
int gameButtonToIcon(int button);
int texIsLoading(void);
void engineSetBlur(int n);
int moveCamera(void);
void npcLookAtCamera(void);
void initPosition(int from, int to);
void initPreSelect(void);
void initPostSelect(void);
void allDone(int cancelled);
void resetName(void);
void switchToNamePad(void);
int doNamePad(void);
void drawNamePad(void);
int getHairStyle(int who);
int changeSkin(int who, int d);
int changeHairStyle(int who, int d);
int changeHairColor(int who, int d);
int changeBeard(int who, int d);

#define FRAME (60.0f * (1.0f / 60.0f))
#define ROUND(x) (int)((x) >= 0.0f ? (x) + 0.5f : (x) - 0.5f)
#define COLOR(alpha, rgb) ((unsigned int)(alpha) << 24 | (rgb))
#define TEXT_W (panelWidth() - indent() - 41)
#define PLAY(name) soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), 0, 1.0f)
#define TARGET targets[playerSelectInfo[curPlayer].target]

// Moves character `who` into one of its animations.
#define START_ANIM(who, format, time, flags)                                                   \
    {                                                                                          \
        sprintf(anim, format, targets[who].name);                                              \
        h = (AnimationHeader *)lumpFindResource(npcLumpName, anim);           \
        if (h)                                                                                 \
            animAddTransitionTo((AnimationState *)&targetObjs[who]->animation, h, time, flags); \
    }

static inline float lerp(float t, int a, int b)
{
    return a + (b - a) * t;
}

// The panel is narrower in English.
static inline int panelWidth(void)
{
    return language ? 334 : 269;
}

static inline int indent(void)
{
    return language ? 4 : 9;
}

// The body's alpha follows the fade; at its dark end the next mode starts.
static inline void runFade(void)
{
    if (flareAlpha_00486D3C == 1.0f)
        flareDelta_00486D44 = 0.0f;
    if (flareDelta_00486D44 < 0.0f && flareAlpha_00486D3C == 0.0f) {
        selectMode = newMode;
        flareDelta_00486D44 = 0.077f;
    }
    bodyAlpha = flareAlpha_00486D3C;
}

static inline void runMsgAlpha(void)
{
    msgAlpha += msgAlphaDelta;
    if (msgAlpha >= 0x7F)
        msgAlpha = 0x7E;
    if (msgAlpha < 0)
        msgAlpha = 0;
}

void playerSelectionTask(void)
{
    unsigned short text[0x100];
    char name[0x80];
    char anim[0x80];
    int who = playerSelectInfo[curPlayer].target;

    throb = (sinf((frameNm & 63) * (1.0f / 63.0f) * 2.0f * 3.14159265f) + 1.0f) * 0.5f;
    throbR = ROUND(throb * 46.0f) + 109;
    throbG = ROUND(throb * 43.0f) + 110;
    throbB = 104;
    throbA = (int)(flareAlpha_00486D3C * 95.0f);
    if (coreLoading || gameCam->GetMode())
        return;
    AnimationHeader *h;
    for (int i = 0; i < 10; i++) {
        if (targetObjs[i] && (targetObjs[i]->animation.status & 0x80) && targetObjs[i]->animation.count < 2) {
            if (targetObjs[i]->animation.status & 8)
                sprintf(anim, "%s_intro3.anm", targets[i].name);
            else
                sprintf(anim, "%s_intro1.anm", targets[i].name);
            h = (AnimationHeader *)lumpFindResource(npcLumpName, anim);
            if (h)
                animAddTransitionTo((AnimationState *)&targetObjs[i]->animation, h, 0.2f, 3);
        }
    }
    moveCamera();
    npcLookAtCamera();
    if (firstTime_00486D88) {
        hermiteTime = 0.0f;
        if (hudFadeScreen(texIsLoading() ? 0 : -8))
            return;
        firstTime_00486D88 = 0;
    }
    if (flareDelta_00486D44 == 0.0f) {
        if (hermiteTime == 0.0f && lockAlpha == 0) {
            bodyAlpha += 0.109f * FRAME;
            if (bodyAlpha > 1.0f)
                bodyAlpha = 1.0f;
        } else {
            bodyAlpha -= 0.130991f * FRAME;
            if (bodyAlpha < 0.0f)
                bodyAlpha = 0.0f;
        }
        flareAlpha_00486D3C = bodyAlpha;
        if (headerAlpha != 1.0f) {
            headerAlpha += 0.109f * FRAME;
            if (headerAlpha > 1.0f)
                headerAlpha = 1.0f;
        }
    } else {
        flareAlpha_00486D3C += flareDelta_00486D44 * FRAME;
        if (flareAlpha_00486D3C > 1.0f)
            flareAlpha_00486D3C = 1.0f;
        if (flareAlpha_00486D3C < 0.0f)
            flareAlpha_00486D3C = 0.0f;
    }

    switch (selectMode) {
    case 0:
        selectMode = 1;
        hermDeltaScale = 0.146002f;
        flareDelta_00486D44 = 0.0f;
        break;
    case 1: {
        if (requestToExit) {
            if (curPlayer > playerSelectStartPlayer) {
                runMsgAlpha();
                usprintf(text, textGetString("selectPrevPlayer"), curPlayer, 0, 0, 0, 0, 0, 0, 0);
                usprintf(hudFooterUni, textGetString("MemcardYesNo"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
                hudShowMsg(textGetString("selectPrevPlayerTitle"), text, hudFooterUni, msgAlpha, 0, 0);
                if (msgAlpha == 0x7E) {
                    if (pad[curPlayer].pressed & padAcceptButton)
                        msgAlphaDelta = -17;
                    else if (pad[curPlayer].pressed & padBackButton)
                        msgAlphaDelta = -16;
                } else if (msgAlpha == 0 && msgAlphaDelta < 0) {
                    if (msgAlphaDelta == -17) {
                        initPosition(playerSelectInfo[curPlayer].target, playerSelectInfo[curPlayer - 1].target);
                        delta = 0.054f;
                        curPlayer--;
                        who = playerSelectInfo[curPlayer].target;
                        START_ANIM(who, "%s_intro2.anm", 0.2f, 14);
                        selectMode = 8;
                    }
                    requestToExit = 0;
                    msgAlphaDelta = 0;
                }
            } else {
                int answer = hudRunYesNo(playerSelectExitMessage, 0, curPlayer, 0, 0);
                if (answer == 2)
                    allDone(1);
                else if (answer == 1)
                    requestToExit = 0;
            }
        } else if (flareDelta_00486D44 == 0.0f) {
            if (hermiteTime == 0.0f) {
                hermDeltaScale = 1.0f;
                if (playerSelectInfo[curPlayer].target < 9 && (pad[curPlayer].buttons & 0x802000)) {
                    delta = 0.054f;
                    charDelta = 1;
                    initPosition(playerSelectInfo[curPlayer].target, playerSelectInfo[curPlayer].target + 1);
                    engineSetBlur(73);
                } else if (playerSelectInfo[curPlayer].target && (pad[curPlayer].buttons & 0x408000)) {
                    delta = 0.054f;
                    charDelta = -1;
                    engineSetBlur(73);
                    initPosition(playerSelectInfo[curPlayer].target, playerSelectInfo[curPlayer].target - 1);
                } else if (pad[curPlayer].pressed & padAcceptButton) {
                    maxSlider = targets[who].sliders + 3;
                    flareDelta_00486D44 = -0.077f;
                    flareAlpha_00486D3C = bodyAlpha;
                    otherHermiteTime = 1.0f;
                    lastSlider = 0;
                    curSlider = 0;
                    PLAY("menu_main_accept.anm");
                } else if (pad[curPlayer].pressed & padBackButton) {
                    msgAlphaDelta = 16;
                    requestToExit = 1;
                    msgAlpha = 0;
                    PLAY("menu_main_back.anm");
                }
            } else if (charDelta && hermiteTime > 0.5f) {
                if (charDelta > 0)
                    playerSelectInfo[curPlayer].target++;
                if (charDelta < 0)
                    playerSelectInfo[curPlayer].target--;
                charDelta = 0;
            }
        } else if (flareDelta_00486D44 < 0.0f) {
            if (flareAlpha_00486D3C == 0.0f) {
                resetName();
                START_ANIM(who, "%s_intro2.anm", 0.2f, 14);
                char *voices[10] = {"bwm014b", "bwf014a", "erm017_altc", "erf031a", "ecm049", "ecf031a", "ewm114", "ewf053", "esm017_alta", "esf045"};
                sprintf(anim, "%s.vag", voices[who]);
                soundPlaySound((_vagHeader *)lumpFindResource(playerSelectSoundLump, anim), 0, 1.0f, 1.0f, 0.0f);
                selectMode = 2;
                flareDelta_00486D44 = 0.077f;
            }
            bodyAlpha = flareAlpha_00486D3C;
        } else {
            if (flareDelta_00486D44 > 0.0f && flareAlpha_00486D3C == 1.0f)
                flareDelta_00486D44 = 0.0f;
            bodyAlpha = flareAlpha_00486D3C;
        }

        fontStart(smallFont, 6, COLOR(bodyAlpha * 99.0f, 0x316864), -1);
        int classH, strengthsH, descriptionH;
        classH = fontPrintWrapu(0, 0, textGetString(TARGET.className), TEXT_W, -100, -100, 17);
        sprintf(name, "%s_description", TARGET.name);
        descriptionH = fontPrintWrapu(0, 0, textGetString(name), TEXT_W, -100, -100, 17);
        sprintf(name, "%s_strengths", TARGET.name);
        strengthsH = fontPrintWrapu(0, 0, textGetString(name), TEXT_W, -100, -100, 17);
        int y = 40;
        fontPrintu(41, y, textGetString("selectClass"), 1000000);
        fontPrintu(41, y + (classH + 19), textGetString("selectSex"), 1000000);
        fontPrintu(41, y + (classH + 53), textGetString("selectDescription"), 1000000);
        fontPrintu(41, y + (classH + 53 + descriptionH + 19), textGetString("selectStrengths"), 1000000);
        fontPrintu(41, y + (classH + 53 + descriptionH + 36 + strengthsH + 2), textGetString("selectWeaknesses"), 1000000);
        fontEnd();
        fontStart(smallFont, 6, COLOR(bodyAlpha * 79.0f, 0x585E5D), -1);
        int x = indent() + 41;
        fontPrintWrapu(x, 57, textGetString(TARGET.className), TEXT_W, -50, 600, 17);
        fontPrintu(x, y + (classH + 36), textGetString(TARGET.sexName), 1000000);
        sprintf(name, "%s_description", TARGET.name);
        fontPrintWrapu(x, y + (classH + 70), textGetString(name), TEXT_W, -100, 580, 17);
        sprintf(name, "%s_strengths", TARGET.name);
        fontPrintWrapu(x, y + (classH + 53 + descriptionH + 36), textGetString(name), TEXT_W, -100, 580, 17);
        sprintf(name, "%s_weaknesses", TARGET.name);
        fontPrintWrapu(x, y + (classH + 53 + descriptionH + 53 + strengthsH + 2), textGetString(name), TEXT_W, -100, 580, 17);
        fontEnd();
        break;
    }
    case 2: {
        if (flareDelta_00486D44 != 0.0f) {
            runFade();
        } else if (otherHermiteTime != 1.0f) {
            otherHermiteTime += 0.1f * FRAME;
            if (otherHermiteTime > 1.0f)
                otherHermiteTime = 1.0f;
        } else {
            lastSlider = curSlider;
            if (pad[curPlayer].pressed & padAcceptButton) {
                playerSelectInfo[curPlayer].hair = hairStyleSetting[who];
                playerSelectInfo[curPlayer].hairColor = hairColorSetting[who];
                playerSelectInfo[curPlayer].beard = beardSetting[who];
                playerSelectInfo[curPlayer].skin = skinSetting[who];
                newMode = 3;
                statAllocation = 20;
                curStat = 0;
                statAllocWarn = 0;
                for (int i = 0; i < 4; i++)
                    playerSelectInfo[curPlayer].extra[i] = abilityTable[targets[who].armor][i];
                flareDelta_00486D44 = -0.077f;
                PLAY("menu_main_accept.anm");
            } else if (pad[curPlayer].pressed & padBackButton) {
                newMode = 1;
                flareDelta_00486D44 = -0.077f;
                START_ANIM(who, "%s_intro4.anm", 0.3f, 6);
                PLAY("menu_main_back.anm");
            } else if ((pad[curPlayer].repeat & 0x101000) && curSlider) {
                otherHermiteTime = 0.0f;
                curSlider--;
                PLAY("menu_main_accept.anm");
            } else if ((pad[curPlayer].repeat & 0x204000) && curSlider < maxSlider - 1) {
                otherHermiteTime = 0.0f;
                curSlider++;
                PLAY("menu_main_accept.anm");
            }
        }

        int x = indent() + 41;
        int w = panelWidth() - 61;
        int right = x + w;
        usprintf(text, textGetString("selectCustomLookTitle"), padAcceptButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        fontStart(smallFont, 6, COLOR(flareAlpha_00486D3C * 99.0f, 0x316864), -1);
        fontPrintu(41, 49, text, 1000000);
        fontColor(COLOR(flareAlpha_00486D3C * 79.0f, 0x585E5D), -1, 0);
        fontPrintWrapCenteredu(x + (panelWidth() - 61) / 2, 104, textGetString("selectCustomLookSkin"), TEXT_W, -100, 580, 17);
        fontPrintWrapCenteredu(x + (panelWidth() - 61) / 2, 156, textGetString("selectCustomLookHairStyle"), TEXT_W, -100, 580, 17);
        fontPrintWrapCenteredu(x + (panelWidth() - 61) / 2, 208, textGetString("selectCustomLookHairColor"), TEXT_W, -100, 580, 17);
        if (maxSlider == 4)
            fontPrintWrapCenteredu(x + (panelWidth() - 61) / 2, 260, textGetString("selectCustomLookBeard"), TEXT_W, -100, 580, 17);
        fontEnd();
        int y = ROUND(lerp(evalHermite(otherHermiteTime, 0.0f, 1.0f, 0.5f, 0.5f), lastSlider * 52 + 104, curSlider * 52 + 104));
        boxDraw(x, y, right, y + 52, 6, throbR | (unsigned int)(flareAlpha_00486D3C * 128.0f) << 24 | (throbB << 16 | throbG << 8), 1);
        int change;
        if (hudRunSlider(indent() + 51, 130, panelWidth() - 81, 10, 6, (int)(flareAlpha_00486D3C * 128.0f) << 24 | 0x202020,
                         skinSetting[who] / (float)(targets[who].skins - 1), &change, otherHermiteTime == 1.0f && curSlider == 0 ? curPlayer : -1)) {
            if (changeSkin(who, change))
                PLAY("menu_main_toggle.anm");
        }
        if (hudRunSlider(indent() + 51, 182, panelWidth() - 81, 10, 6, (int)(flareAlpha_00486D3C * 128.0f) << 24 | 0x202020,
                         getHairStyle(who) / (float)(targets[who].hairs - 1), &change, otherHermiteTime == 1.0f && curSlider == 1 ? curPlayer : -1)) {
            if (changeHairStyle(who, change))
                PLAY("menu_main_toggle.anm");
        }
        if (hudRunSlider(indent() + 51, 234, panelWidth() - 81, 10, 6, (int)(flareAlpha_00486D3C * 128.0f) << 24 | 0x202020,
                         hairColorSetting[who] / (float)(targets[who].hairColors - 1), &change,
                         otherHermiteTime == 1.0f && curSlider == 2 ? curPlayer : -1)) {
            if (changeHairColor(who, change))
                PLAY("menu_main_toggle.anm");
        }
        if (maxSlider == 4) {
            if (hudRunSlider(indent() + 51, 286, panelWidth() - 81, 10, 6, (int)(flareAlpha_00486D3C * 128.0f) << 24 | 0x202020,
                             (beardSetting[who] + 1) / (float)(targets[who].beards - 1), &change,
                             otherHermiteTime == 1.0f && curSlider == 3 ? curPlayer : -1)) {
                if (changeBeard(who, change))
                    PLAY("menu_main_toggle.anm");
            }
        }
        break;
    }
    case 3: {
        if (flareDelta_00486D44 != 0.0f) {
            runFade();
        } else {
            int done = 0;
            if (statAllocWarn) {
                runMsgAlpha();
                usprintf(hudFooterUni, textGetString("MemcardContinue"), padAcceptButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
                hudShowMsg(textGetString("selectSetStatsWarnTitle"), textGetString("selectSetStatsWarnBody"), hudFooterUni, msgAlpha, 0, 0);
                if (msgAlpha == 0x7E && (pad[curPlayer].pressed & padAcceptButton))
                    msgAlphaDelta = -16;
                if (msgAlphaDelta < 0 && msgAlpha == 0)
                    statAllocWarn = 0;
            } else if (pad[curPlayer].pressed & padAcceptButton) {
                if (statAllocation) {
                    statAllocWarn = 1;
                    msgAlphaDelta = 16;
                } else {
                    PLAY("menu_main_accept.anm");
                    done = 1;
                }
            } else if (pad[curPlayer].pressed & padBackButton) {
                newMode = 2;
                flareDelta_00486D44 = -0.077f;
                PLAY("menu_main_back.anm");
            } else if ((pad[curPlayer].repeat & 0x101000) && curStat) {
                curStat--;
                PLAY("menu_main_accept.anm");
            } else if ((pad[curPlayer].repeat & 0x204000) && curStat < 3) {
                curStat++;
                PLAY("menu_main_accept.anm");
            } else if ((pad[curPlayer].repeat & 0x802000) && statAllocation && playerSelectInfo[curPlayer].extra[curStat] < 100) {
                playerSelectInfo[curPlayer].extra[curStat]++;
                statAllocation--;
                PLAY("menu_main_toggle.anm");
            } else if ((pad[curPlayer].repeat & 0x408000) && playerSelectInfo[curPlayer].extra[curStat] > abilityTable[TARGET.armor][curStat]) {
                playerSelectInfo[curPlayer].extra[curStat]--;
                statAllocation++;
                PLAY("menu_main_toggle.anm");
            }
            if (done) {
                switchToNamePad();
                newMode = 4;
                flareDelta_00486D44 = -0.077f;
            }
        }

        unsigned int color = COLOR(flareAlpha_00486D3C * 79.0f, 0x585E5D);
        usprintf(text, textGetString("selectSetStats"), padAcceptButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        fontStart(smallFont, 6, COLOR(flareAlpha_00486D3C * 99.0f, 0x316864), -1);
        fontPrintWrapu(41, 49, text, TEXT_W, -100, 580, 17);
        fontColor(COLOR(flareAlpha_00486D3C * 79.0f, 0x325D18), -1, 0);
        fontPrintu(41, 83, textGetString("selectStatAllocate"), 1000000);
        usprintf(text, "%d", statAllocation, 0, 0, 0, 0, 0, 0, 0);
        fontPrintCenteredu(panelWidth() - 19, 83, text, 1000000);
        fontColor(color, -1, 0);
        int i;
        for (i = 0; i < 4; i++) {
            if (i == curStat)
                fontColor(throbR | COLOR(throbA, 0) | (throbB << 16 | throbG << 8), -1, 0);
            fontPrintu(41, 117 + i * 17, textGetString(statTable[i]), 1000000);
            usprintf(text, "%d", playerSelectInfo[curPlayer].extra[i], 0, 0, 0, 0, 0, 0, 0);
            fontPrintCenteredu(panelWidth() - 39, 117 + i * 17, text, 1000000);
            if (i == curStat) {
                if (playerSelectInfo[curPlayer].extra[i] != abilityTable[targets[who].armor][i]) {
                    usprintf(text, "%c", gameButtonToIcon(0x8000), 0, 0, 0, 0, 0, 0, 0);
                    fontPrintCenteredu(panelWidth() - 57, 117 + i * 17, text, 1000000);
                }
                usprintf(text, "%c", gameButtonToIcon(0x2000), 0, 0, 0, 0, 0, 0, 0);
                fontPrintCenteredu(panelWidth() - 19, 117 + i * 17, text, 1000000);
            }
            if (i == curStat)
                fontColor(color, -1, 0);
        }
        fontColor(COLOR(flareAlpha_00486D3C * 99.0f, 0x316864), -1, 0);
        if (curStat == 0)
            ustrcpy(text, textGetString("selectStatStrengthDesc"));
        else if (curStat == 1)
            ustrcpy(text, textGetString("selectStatIntelDesc"));
        else if (curStat == 2)
            ustrcpy(text, textGetString("selectStatDexterityDesc"));
        else if (curStat == 3)
            ustrcpy(text, textGetString("selectStatStaminaDesc"));
        fontPrintWrapu(41, i * 17 + 151, text, TEXT_W, -100, 580, 17);
        fontEnd();
        break;
    }
    case 4:
        if (flareDelta_00486D44 != 0.0f) {
            runFade();
        } else {
            int result = doNamePad();
            if (result) {
                if (result == 1) {
                    START_ANIM(who, "%s_intro4.anm", 0.3f, 22);
                    if (curPlayer - playerSelectStartPlayer == playerSelectCount - 1) {
                        hudResetFadeScreen(0);
                        selectMode = 5;
                    } else {
                        newMode = 6;
                        msgAlphaDelta = 16;
                    }
                }
                if (result == -1)
                    newMode = 3;
                flareDelta_00486D44 = -0.077f;
            }
        }
        drawNamePad();
        break;
    case 5:
        bodyAlpha = flareAlpha_00486D3C;
        if (targetObjs[who]->animation.status & 0x80)
            startExitFade = 1;
        if (startExitFade && hudFadeScreen(4) == 0x80)
            allDone(0);
        break;
    case 6:
        if (targetObjs[who]->animation.status & 0x10)
            break;
        runMsgAlpha();
        if (flareDelta_00486D44 != 0.0f)
            runFade();
        usprintf(text, textGetString("selectNextPlayer"), curPlayer + 1, curPlayer + 2, 0, 0, 0, 0, 0, 0);
        usprintf(hudFooterUni, textGetString("MemcardContinueBack"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        hudShowMsg(textGetString("selectNextPlayerTitle"), text, hudFooterUni, msgAlpha, 0, 0);
        if (msgAlpha == 0x7E && (pad[curPlayer].pressed & (padAcceptButton | padBackButton))) {
            if (pad[curPlayer].pressed & padAcceptButton)
                msgAlphaDelta = -17;
            else
                msgAlphaDelta = -16;
        } else if (msgAlpha == 0 && msgAlphaDelta < 0) {
            if (msgAlphaDelta == -17) {
                initPostSelect();
            } else {
                newMode = 4;
                flareDelta_00486D44 = -0.077f;
                START_ANIM(who, "%s_intro2.anm", 0.2f, 14);
            }
            msgAlphaDelta = 0;
        }
        break;
    case 7:
        hermDeltaScale = 0.146002f;
        bodyAlpha = flareAlpha_00486D3C;
        if (hermiteTime == 0.0f) {
            curPlayer++;
            playerSelectInfo[curPlayer].target = 0;
            initPreSelect();
        }
        break;
    case 8:
        hermDeltaScale = 0.146002f;
        if (hermiteTime == 0.0f) {
            switchToNamePad();
            selectMode = 4;
        }
        break;
    }

    if (selectMode == 6 || selectMode == 7)
        return;
    if (bodyAlpha * 76.0f != 0.0f)
        textureSmoothBorder(21, 29, panelWidth(), 374, 6, COLOR(bodyAlpha * 76.0f, 0), 1, 0, 0);
    if (flareAlpha_00486D3C * 75.0f != 0.0f) {
        if (selectMode == 1) {
            if (playerSelectInfo[curPlayer].target > 0 && playerSelectInfo[curPlayer].target < 9)
                usprintf(text, textGetString("SelectPromptPrevNext"), 127.0f, padAcceptButtonFontChar, padBackButtonFontChar, 128.0f, 0, 0, 0, 0);
            else if (playerSelectInfo[curPlayer].target < 9)
                usprintf(text, textGetString("SelectPromptNext"), padAcceptButtonFontChar, padBackButtonFontChar, 128.0f, 0, 0, 0, 0, 0);
            else
                usprintf(text, textGetString("SelectPromptPrev"), 127.0f, padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0);
        } else if (selectMode == 4 || selectMode == 6) {
            usprintf(text, textGetString("SelectPromptName"), padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
        } else {
            usprintf(text, textGetString("SelectPrompt"), padAcceptButtonFontChar, padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
        }
        fontStart(smallFont, 6, COLOR(flareAlpha_00486D3C * 99.0f, 0x316864), (int)(flareAlpha_00486D3C * 128.0f));
        fontPrintCenteredu(320, 410, text, 1000000);
        fontEnd();
        int w = fontStringSizeu(smallFont, text, 1000000) + 40;
        textureSmoothBorder(320 - w / 2, 408, w, 32, 6, COLOR(flareAlpha_00486D3C * 75.0f, 0), 0, 0, 0);
    }
}
