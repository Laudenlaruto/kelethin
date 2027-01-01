// drawNamePad (unit main/playerSelectionStart): the name entry screen: the letter grid with the chosen cell, the two wide buttons, the
// help lines, the bar that slides to the chosen cell and the name typed so far.
#include "net.h"
#include "select.h"

struct Font;
extern Font *smallFont;
extern Font *mediumFont;
extern float flareAlpha_00486D3C;
extern int nameGridCount;
extern int nameGridPos;
extern int nameGridW;
extern float nameGridSrcX, nameGridSrcY, nameGridSrcW;
extern float nameGridDstX, nameGridDstY, nameGridDstW;
extern float otherHermiteTime;
extern int throbR, throbG, throbB, throbA;
extern unsigned char fontGrid[];
extern char language;
extern int curPlayer;
extern int frameNm;

extern "C" char *strcpy(char *, const char *);
extern "C" char *strcat(char *, const char *);
unsigned short *textGetString(char *name);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
int gameButtonToIcon(int button);
float evalHermite(float t, float p0, float p1, float m0, float m1);
void fontStart(Font *f, int a, unsigned int color, int b);
void fontEnd(void);
void fontColor(unsigned int color, int a, int b);
void fontScissor(int x0, int y0, int x1, int y1);
void fontPrint(int x, int y, char *text, int size);
void fontPrintu(int x, int y, unsigned short *text, int size);
void fontPrintCenteredu(int x, int y, unsigned short *text, int size);
void fontPrintWrapu(int x, int y, unsigned short *text, int w, int a, int b, int c);
int fontStringSize(Font *f, char *text, int size);
void rectangleDraw(int x0, int y0, int x1, int y1, int a, unsigned int color);

static inline int higher(int a, int b)
{
    return b < a ? a : b;
}

static inline float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

#define ROUND(f) ((int)((f) >= 0.0f ? (f) + 0.5f : (f) - 0.5f))
#define THROB (throbR | (throbG << 8) | (throbB << 16) | (throbA << 24))
#define FADED(rgb, alpha) (((unsigned int)(flareAlpha_00486D3C * (alpha)) << 24) | (rgb))

void drawNamePad(void)
{
    unsigned short text[0x80];
    int i, x, y;
    nameGridW = 10;
    fontStart(mediumFont, 6, FADED(0x585E5D, 79.0f), -1);
    for (i = 0; i < nameGridCount; i++) {
        text[0] = fontGrid[i];
        text[1] = 0;
        if (i == nameGridPos)
            fontColor(THROB, -1, 0);
        int shift = language ? 29 : 0;
        fontPrintCenteredu(i % nameGridW * 20 + shift + 61, i / nameGridW * 20 + 109, text, 1000000);
        if (i == nameGridPos)
            fontColor(FADED(0x585E5D, 79.0f), -1, 0);
    }
    y = i / nameGridW * 20 + 109;
    int shift = 0;
    if (language)
        shift = 29;
    x = shift + 198;
    if (nameGridPos == -2)
        fontColor(THROB, -1, 0);
    fontPrintCenteredu(x - 35, y, textGetString("selectSetNameSpace"), 1000000);
    if (nameGridPos == -2)
        fontColor(FADED(0x585E5D, 79.0f), -1, 0);
    fontColor(FADED(0x585E5D, 79.0f), -1, 0);
    if (nameGridPos == -1)
        fontColor(THROB, -1, 0);
    fontPrintCenteredu(x + 35, y, textGetString("selectSetNameDone"), 1000000);
    if (nameGridPos == -1)
        fontColor(FADED(0x585E5D, 79.0f), -1, 0);

    y = i / nameGridW * 20 + 149;
    fontColor(FADED(0x585E5D, 79.0f), (int)(flareAlpha_00486D3C * 128.0f), 0);
    usprintf(text, textGetString("selectSetNameShift"), gameButtonToIcon(8), 0, 0, 0, 0, 0, 0, 0);
    fontPrintu(81, y, text, 1000000);
    y += 20;
    usprintf(text, textGetString("selectSetNameDelete"), gameButtonToIcon(128), 0, 0, 0, 0, 0, 0, 0);
    fontPrintu(81, y, text, 1000000);
    y += 20;
    usprintf(text, textGetString("selectSetNameLetter"), gameButtonToIcon(64), 0, 0, 0, 0, 0, 0, 0);
    fontPrintu(81, y, text, 1000000);
    fontEnd();

    float t = evalHermite(otherHermiteTime, 0.0f, 1.0f, 0.5f, 0.5f);
    float fx = lerp(nameGridSrcX, nameGridDstX, t);
    x = ROUND(fx);
    float fy = lerp(nameGridSrcY, nameGridDstY, t);
    y = ROUND(fy);
    float fw = lerp(nameGridSrcW, nameGridDstW, t);
    int w = ROUND(fw);
    rectangleDraw(x - w / 2, y - 9, x - w / 2 + w, y + 11, 6, FADED(0x1E3053, 96.0f));

    fontStart(smallFont, 6, FADED(0x316864, 99.0f), -1);
    unsigned short *prompt = textGetString("selectSetName");
    int right = language ? 334 : 269;
    int border = language ? 4 : 9;
    fontPrintWrapu(41, 49, prompt, right - border - 41, -100, 580, 17);
    fontEnd();

    char name[0x80];
    fontStart(mediumFont, 6, FADED(0x585E5D, 79.0f), -1);
    int margin = language ? 4 : 9;
    x = margin + 41;
    y = higher(0, fontStringSize(mediumFont, playerSelectInfo[curPlayer].name, 100000) - 169);
    fontScissor(x, 0, 640, 448);
    strcpy(name, playerSelectInfo[curPlayer].name);
    if (frameNm & 0x20)
        strcat(name, "_");
    fontPrint(x - y, 83, name, 100000);
    fontScissor(0, 0, 640, 448);
    fontEnd();
}
