// menuDraw (unit main/menuRun): draws the debug menu.
#include "debugrecall.h"
#include "font.h"
#include "texture.h"
#include "vec.h"

extern float t_004844E8;                // 0..1: how far the menu has faded in
extern float coreInterfaceBrightness[];
extern float commThresh;
extern int frontEndRunning;
extern int GLISTSIZE;
extern unsigned long long *glistp;
extern unsigned long long *gstart;
float evalHermite(float t, float p0, float p1, float m0, float m1);
unsigned colorScale(unsigned color, float f);
unsigned lerpColor(unsigned a, unsigned b, float t);
unsigned short *textGetString(char *name);
int queryInventoryItem(char *name, int player);
char *strstr(const char *s, const char *what);
int strcmp(const char *a, const char *b);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void ustrcpy(unsigned short *dst, unsigned short *src);
void ustrcpy(unsigned short *dst, char *src);
void ustrcat(unsigned short *dst, unsigned short *src);
void ustrcat(unsigned short *dst, char *src);
int fontStringSizeu(Font *f, unsigned short *text, int most);
void fontStart(Font *font, int a, unsigned color, int b);
void fontColor(unsigned color, int a, int b);
void fontPrintCenteredu(int x, int y, unsigned short *text, int most);
void fontEnd();
void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned flags);
void textureSmoothBorder(int x, int y, int w, int h, int color, unsigned flags, int a, int b, int c);
void textureDrawBorder(int x, int y, int w, int h, int color, unsigned flags, char *unused, int a, int b);

static inline float lerpF(float a, float b, float t) { return a + (b - a) * t; }
static inline int minI(int a, int b) { return a < b ? a : b; }
static inline int maxI(int a, int b) { return a > b ? a : b; }
static inline int roundF(float f) { return f >= 0.0f ? (int)(f + 0.5f) : (int)(f - 0.5f); }

// A thin mark at `f` (0..1) of the bar in the box (x1, y1)..(x2, y2).
static inline void drawMark(int x1, int y1, int x2, int y2, float f)
{
    int mark = (int)(x1 + 2 + (x2 - x1 - 4) * f);
    rectangleDraw(mark - 1, y1 + 2, mark + 1, y2 - 2, 7, 0x80808080);
}

// A slider: its bar up to `f` (0..1), the rest of it dark, and a frame around it.
static inline void drawBar(int x1, int y1, int x2, int y2, float f)
{
    rectangleDraw(x1 + 2, y1 + 2, (int)(x1 + 2 + (x2 - x1 - 4) * f), y2 - 2, 7, 0x800C2B40);
    rectangleDraw(x1 + 2, y1 + 2, x2 - 2, y2 - 2, 7, 0x80000000);
    rectangleDraw(x1, y1, x2, y2, 7, 0x80808080);
}

// Draws the menu with its lines centred on (x, y): scrolled so that the selected line can be seen, the selected line fading to `selColor` and the one
// before back to `color`; a line's kind (Menu::color) is 3 on/off, 4 a slider, 8 a slider with a mark, 5 not selectable, 6 blue, 7 red. Then the bars of
// the sliders, and the frames around the selected line and around the menu.
void menuDraw(int x, int y, Menu *menu, unsigned color, unsigned selColor, Font *font, _texture *tex, int player)
{
    if (GLISTSIZE - (glistp - gstart) < 3000)
        return;
    int n = 0;
    int i;
    for (i = 0; menu[i].name; i++)
        n += !(menu[i].flags & 1);
    int h = n * 22;
    int selected = menu[i].color & 0x7F;
    int previous = menu[i].color >> 8;
    float width = 0.0f;
    float t = evalHermite(t_004844E8, 0.0f, 1.0f, 0.5f, 0.5f);
    h += 6;
    int widest = 0;
    float wOld = 0.0f;
    float wNew = 0.0f;
    int scroll = 0;
    while (selected * 22 - h / 2 + 237 + scroll < 20)
        scroll += 22;
    while (selected * 22 - h / 2 + 237 + scroll > 400)
        scroll -= 22;
    if (scroll)
        t_004844E8 = 1.0f;
    int yOld = 0;
    int yNew = 0;
    fontStart(font, 7, colorScale(color, coreInterfaceBrightness[0]), -1);
    int line = 0;
    for (int i = 0; menu[i].name; i++) {
        if (menu[i].flags & 1)
            continue;
        unsigned short text[128];
        int tx = x;
        int ty = y - h / 2 + line * 22 + scroll - 3;
        line++;
        if (strstr(menu[i].name, "menu_")) {
            if (!strcmp(menu[i].name, "menu_recall"))
                usprintf(text, textGetString("menu_recall"), queryInventoryItem("recallpotion", player), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            else
                ustrcpy(text, textGetString(menu[i].name));
        } else
            ustrcpy(text, menu[i].name);
        int w = 0;
        switch (menu[i].color) {
        case 3:
            ustrcat(text, " : ");
            ustrcat(text, *menu[i].value ? textGetString("on") : textGetString("off"));
            w = 2;
            break;
        case 4:
        case 8:
            w = 156;
            tx = x - fontStringSizeu(font, text, 1000000) / 2 - 23;
            break;
        }
        w += fontStringSizeu(font, text, 1000000) + 40;
        if (w > widest)
            widest = w;
        if (i == previous) {
            wOld = w;
            yOld = ty;
        }
        if (i == selected) {
            wNew = w;
            yNew = ty;
        }
        bool lit = i == selected || i == previous;
        if (lit) {
            if (i == selected)
                fontColor(colorScale(lerpColor(color, selColor, t_004844E8), coreInterfaceBrightness[0]), -1, 0);
            else
                fontColor(colorScale(lerpColor(color, selColor, 1.0f - t_004844E8), coreInterfaceBrightness[0]), -1, 0);
        }
        if (menu[i].color == 5)
            fontColor(colorScale(color, coreInterfaceBrightness[0] * 0.5f), -1, 0);
        if (menu[i].color == 8)
            fontColor(colorScale(color, coreInterfaceBrightness[0] * 0.5f), -1, 0);
        if (menu[i].color == 6)
            fontColor(colorScale(0x80202040, coreInterfaceBrightness[0]), -1, 0);
        if (menu[i].color == 7)
            fontColor(colorScale(0x80402020, coreInterfaceBrightness[0]), -1, 0);
        fontPrintCenteredu(tx, ty, text, 1000000);
        if (lit || menu[i].color == 5 || menu[i].color == 6 || menu[i].color == 7 || menu[i].color == 8)
            fontColor(colorScale(color, coreInterfaceBrightness[0]), -1, 0);
    }
    fontEnd();
    line = 0;
    for (int i = 0; menu[i].name; i++) {
        if (menu[i].flags & 1)
            continue;
        int y0 = y - h / 2 + line * 22 + scroll;
        line++;
        switch (menu[i].color) {
        case 8:
            drawMark(x - 20, y0 + 4, x + 100, y0 + 17, commThresh);
        case 4:
            drawBar(x - 20, y0 + 4, x + 120, y0 + 17, *(float *)menu[i].value);
            break;
        }
    }
    width = lerpF(wOld, wNew, t);
    int bw = roundF(width);
    int by = roundF(lerpF(yOld, yNew, t));
    textureSmoothBorder(320 - bw / 2, by, bw, (by & 1) + 32, 7, 0x300000FF, 0, 0, 0);
    if (!frontEndRunning) {
        textureDrawBorder(313 - widest / 2, maxI(0, y - h / 2 - 10), widest + 14, minI(448, h + 20), 7, 0x80808080, 0, 0, 0);
    }
}
