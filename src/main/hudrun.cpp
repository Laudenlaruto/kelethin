// main/hudMsgCallback's runHUD, in a file of its own (see playeritemscan.cpp).
#include "pad.h"
#include "net.h"
#include "inventory.h"
#include "mcconfig.h"
#include "hud.h"
#include "texture.h"
#include "resource.h"
#include "player.h"

extern int gameNoDraw;
extern char hudNoDraw;
extern int shopRunning;
extern int nmPlayers;
extern int frameNm;
extern unsigned long long *glistp;
extern unsigned long long *gstart;
extern int GLISTSIZE;
extern int gameFlags[4];
extern Font *smallFont;
extern int experienceTable[];
extern int commNameMask;
extern int levelUpFade[4];
extern _texture *crystalTex[4];         // the coloured gem of each player
extern _texture *globalIcons[38];
extern int fadeTimer[4][7];             // per player: the countdowns, the places and the opacity of the fading HUD icons
extern int fadeIconY[4][7];
extern int iconAlpha[4][7];
extern int healthPotionsLeft[4];
extern int manaPotionsLeft[4];
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern "C" char *strcpy(char *, const char *);
extern "C" __SIZE_TYPE__ strlen(const char *);
int netPlayerIsConnected(int p);
int netPlayerIsLocal(int p);
void *lumpFindResource(char *lump, char *name);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontColor(unsigned int color, int a, int b);
void fontEnd();
int fontStringSize(Font *font, char *text, int n);
void fontPrint(int x, int y, char *text, int n);
void fontPrintCentered(int x, int y, char *text, int n);
void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void textureDrawSuperColor(_texture *t, int x, int y, int a, unsigned int color, int x1, int y1, int x2, int y2, char flipU, char flipV);
unsigned int playerGetMarkerColor(int p, int alpha);
void drawNewestQuickSpellMenu(int p, int a, int b, char c, long d);

inline bool cameraFollows() { return gameCam->mode == 1; }

// A colour from its parts, red in the low byte.
static inline unsigned int rgba(int r, int g, int b, int a) { return (a << 24) | (b << 16) | (g << 8) | r; }

// Moves the opacity of icon `i`: up while its timer is above `in`, down once it is below `out`, between 0 and 128.
static inline void fadeIcon(int p, int i, int in, int out)
{
    if (fadeTimer[p][i] > in)
        iconAlpha[p][i - 3] += 4;
    if (fadeTimer[p][i] < out)
        iconAlpha[p][i - 3] -= 4;
    if (iconAlpha[p][i - 3] < 0)
        iconAlpha[p][i - 3] = 0;
    else if (iconAlpha[p][i - 3] > 128)
        iconAlpha[p][i - 3] = 128;
}

// The part of a bar that a potion will still fill, no further than the window of the player reaches.
#define DRAW_POOL(bar, now, max, pool, y0, y1, color) \
    if ((pool) > 0.0f) { \
        float total = (int)((now) + (pool)); \
        int from = (int)((now) / (max) * span); \
        if (total > (max)) \
            total = (int)(max); \
        int to = (int)(total / (max) * span); \
        int first = (bar); \
        int start = first + from; \
        int offset = from + 8; \
        int right = left + (to - from) + offset; \
        if (p == 0) { \
            if (right > 180) \
                right = 180; \
        } else if (p == 1) { \
            if (right > 605) \
                right = 605; \
        } else if (p == 2) { \
            if (right > 333) \
                right = 333; \
        } else { \
            if (right > 447) \
                right = 447; \
        } \
        rectangleDraw(start, y0, right, y1, 6, color); \
    }

#define COLOR(r, g, b, a) (((b) | (((r) << 16) | ((g) << 8))) | ((a) << 24))

// The status bar of player `p`: health, experience and mana as bars (what a potion will still give in a paler colour), the name, the
// level and, while points are left to spend, its glow; then the icons that fade in and out above it, with the potions left.
void runHUD(int p)
{
    if (gameNoDraw || hudNoDraw || shopRunning || !cameraFollows())
        return;
    if (!netPlayerIsConnected(p))
        return;
    void *hud = lumpLoad("hud.lmp");
    PlayerGold *g = &player[p];
    int places[4] = {12, 478, 167, 323};
    int x = places[p];
    int left = x + 7;
    if (!g->creature)
        return;
    if (((Player *)g->creature)->vehicle)
        return;
    if (GLISTSIZE - (glistp - gstart) < 3000)
        return;
    int span = 99;
    int bright = 128;
    if (gameFlags[p] & 1) {
        gameFlags[p] &= ~1;
        bright = 255;
    }
    {
        char name[80];
        sprintf(name, "bar_red%02d.tex", (frameNm >> 2) % 11);
        _texture *tex = (_texture *)lumpFind(hud, name)->offset;
        textureDrawSuperColor(tex, x + 15, 46, 6, COLOR(bright, bright, bright, 128), x + 15, 24, (int)(x + 15 + g->hp / g->hpv.maxHp * span), 124, 0, 0);
    }
    DRAW_POOL(x + 15, g->hp, g->hpv.maxHp, g->hpv.healthPool, 47, 51, 0x80000060)
    DRAW_POOL(left + 8, g->energy.current, g->energy.max, g->energy.pool, 66, 70, 0x805A4632)
    if (g->takenLevel > 0) {
        char name[80];
        sprintf(name, "bar_green%02d.tex", (frameNm >> 2) % 11);
        int from = experienceTable[g->takenLevel - 1];
        int next = experienceTable[g->takenLevel];
        _texture *tex = (_texture *)lumpFind(hud, name)->offset;
        textureDrawSuperColor(tex, left + 8, 56, 6, 0x80808080, left + 8, 24, (int)(left + 8 + (float)(g->experience - from) / (float)(next - from) * span), 124, 0, 0);
    }
    {
        char name[80];
        sprintf(name, "bar_blue%02d.tex", (frameNm >> 2) % 11);
        int alpha = 128;
        if (((Player *)g->creature)->castDelay > 0)
            alpha = 42;
        _texture *tex = (_texture *)lumpFind(hud, name)->offset;
        textureDrawSuperColor(tex, left + 8, 63, 6, (alpha << 24) | 0xACACAC, left + 8, 24, (int)(left + 8 + g->energy.current / g->energy.max * span), 124, 0, 0);
    }
    int pulse = (int)(isin(frameNm << 10) * 25.0f);
    fontStart(smallFont, 5, 0x80323C3C, -1);
    if (player[p].level > player[p].takenLevel)
        fontColor(COLOR(pulse / 2 + 50, pulse / 2 + 60, pulse / 2 + 60, 128), -1, 0);
    char label[64];
    sprintf(label, "%s", g->name);
    while (fontStringSize(smallFont, label, 100000) >= 120 && strlen(label) > 5)
        label[strlen(label) - 1] = 0;
    if (strlen(label) != strlen(g->name))
        strcpy(label + strlen(label), "...");
    unsigned int color = 0x80323C3C;
    if (nmPlayers >= 2)
        color = playerGetMarkerColor(p, 128);
    if ((commNameMask >> p) & 1) {
        if ((frameNm / 32) & 1)
            color = COLOR(((color >> 16) & 0xFF) >> 1, ((color >> 8) & 0xFF) >> 1, (color & 0xFF) >> 1, (int)(color >> 24));
    }
    fontColor(color, -1, 0);
    fontPrintCentered(left + 66, 8, label, 10000);
    fontEnd();
    char barName[80];
    sprintf(barName, "hud_statusbar00.tex", 0);
    fontStart(smallFont, 6, 0x80323C3C, -1);
    if (player[p].level > player[p].takenLevel)
        fontColor(COLOR(pulse / 2 + 50, pulse / 2 + 60, pulse / 2 + 60, 128), -1, 0);
    sprintf(label, "%d", g->level);
    fontPrintCentered(left + 122, 43, label, 10000);
    fontEnd();
    _texture *status = (_texture *)lumpFind(hud, barName)->offset;
    if (player[p].creature && !(player[p].creature->flags & 8) && player[p].hp > 0.0f && player[p].level > player[p].takenLevel) {
        levelUpFade[p] += 4;
        if (levelUpFade[p] >= 128)
            levelUpFade[p] = 128;
        static ResourceMap levelUpIcon("icons.lmp", "levelup.tex");
        int iconPlaces[4] = {0, 483, 159, 319};
        _texture *glow = (_texture *)lumpFindResource("hud.lmp", "hud_statusbar00glow.tex");
        int c = pulse + 103;
        textureDrawSuperColor(glow, left - 3, 26, 6, COLOR(c, c, c, levelUpFade[p]), 0, 0, 1000, 1000, 0, 0);
    }
    if (nmPlayers >= 2)
        textureDrawColor(crystalTex[p], left + ((short)status->width >> 1) - ((short)crystalTex[p]->width >> 1) - 16, 29, 6, 0x80808080);
    textureDrawSuperColor(status, left - 3, 26, 6, 0x80808080, 0, 0, 1000, 1000, 0, 0);
    int glare = (int)(isin(frameNm << 10) * 25.0f);
    for (int i = 0; i < 7; i++) {
        int iconPlaces[4] = {0, 477, 162, 321};
        int ix = iconPlaces[p] + 37;
        int row = fadeIconY[p][i];
        int dx = 0;
        if (fadeTimer[p][i] && netPlayerIsLocal(p)) {
            int icon = 0;
            if (i == 0) {
                icon = 33;
                row = 1;
                dx = 51;
            } else if (i == 1) {
                icon = 31;
                row = 0;
                dx = -17;
            } else if (i == 2) {
                icon = 32;
                row = 1;
                dx = -17;
            } else if (i == 3) {
                icon = 30;
                row = 0;
                dx = 51;
            } else if (i == 6) {
                icon = 36;
                row = 0;
                dx = 51;
            } else if (i == 4) {
                icon = 34;
                row = 0;
                dx = -17;
            } else if (i == 5) {
                icon = 35;
                row = 1;
                dx = -17;
            }
            if (i == 6 || i == 4 || i == 5) {
                if (i >= 3) {
                    fadeIcon(p, i, 81, 38);
                    int layer = 4;
                    fontStart(smallFont, layer, rgba(0xE4, 0x80, 0x40, iconAlpha[p][i - 3]), -1);
                    int n = 0;
                    if (i == 6) {
                        if (player[p].equipped[8])
                            n = player[p].equipped[8]->quantity;
                    } else if (i == 4) {
                        n = healthPotionsLeft[p];
                    } else if (i == 5) {
                        n = manaPotionsLeft[p];
                    }
                    if (n >= 0) {
                        char text[16];
                        sprintf(text, "x %d", n);
                        fontPrint(ix + dx + 31, row * 27 + 81, text, 100000);
                        fontEnd();
                        int c = glare + 103;
                        textureDrawColor(globalIcons[icon], ix + dx, row * 27 + 82, layer, COLOR(c, c, c, iconAlpha[p][i - 3]));
                    }
                }
            } else {
                int c = glare + 103;
                textureDrawColor(globalIcons[icon], ix + dx, row * 27 + 82, 4, COLOR(c, c, c, 128));
            }
            fadeTimer[p][i]--;
            if (fadeTimer[p][i] <= 0)
                fadeIconY[p][i] = 0;
        }
    }
    drawNewestQuickSpellMenu(p, 0, 0, 0, 0);
}
