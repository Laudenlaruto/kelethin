// main/HudDaemon's drawNewestQuickSpellMenu, in a file of its own.
#include "net.h"
#include "item.h"
#include "pad.h"
#include "font.h"
#include "texture.h"
#include "gameobject.h"
#include "resource.h"

extern int curBoxOld[4];
extern int hudQuickSpellOn[4];
extern int quickSpellAlpha[4] asm("a.1122");       // how opaque the menu of each player is, 0 to 128
extern int spellButton1[4], spellButton2[4];
extern int equipButton;
extern struct pad netLocalPad[4];
extern char hudBustCovered;
extern char hudNetWaiting;
extern char debugPauseMenuOn;
extern char interfaceOn;
extern int gamePause;
extern int gameControlPaused;
extern int drawFrameNm;
extern int nmPlayers;
extern Font *smallFont;
extern _texture *globalIcons[38];
extern ResourceMap spellBook, emptySpell;
class MenuSkill {                       // Skill as far as this uses it
public:
    char *name;                         // 0x00
    char pad04[0x60 - 0x04];
    virtual void vfn0();
    virtual void vfn1();
    virtual void vfn2();
    virtual void vfn3();
    virtual void vfn4();
    virtual void vfn5();
    virtual void vfn6();
    virtual _texture *getIcon();        // vtable slot 0x40
};
extern MenuSkill *skills[];

extern "C" char *strcat(char *dst, const char *src);
int DLG_Active(void);
int MC_Busy(void);
int engineTaskActive(char *name);
int netPlayerIsLocal(int p);
void netBlankControllerButtons(int p, int a, int b);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(struct AnimationHeader *h, GameObject *at, float volume);
unsigned short *textGetString(char *name);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontPrint(int x, int y, char *text, int n);
void fontPrintCenteredu(int x, int y, unsigned short *text, int n);
void fontEnd();
float evalHermite(float t, float p0, float p1, float m0, float m1);
float icos(int a);
float isin(int a);
int hudGetRemappedButtonIcon(int p, int slot);
void msgHudAssignQuickSpell(int p, int slot, int box);
void msgHudAssignSpellBookSpell(int p, int box, int isSkill, long id);

inline bool isFree(short skill) { return skill == -1; }
inline bool cameraFollows(Camera *c) { return c->mode == 1; }

#define SHADE(p) ((quickSpellAlpha[p] << 24) | 0x808080)

inline unsigned int rgba(int r, int g, int b, int a) { return (a << 24) | (b << 16) | (g << 8) | r; }

// The part of a player from 0xC on: retail works out this address (0x1c5624) before the loop over the slots.
struct PlayerSpells {
    char pad0[0x5C10];
    signed char quickSpell[2];  // 0x5C10, 0x5C1C of the player: the two quick spells
};

// The ring of the eight learned spells of player `p` around the spell book, in column `column` of the screen: the pad's direction
// chooses one of them, and the two spell buttons make it a quick spell. In the inventory (`inBook`) the ring stands lower and the
// equip button puts the skill or feat `id` into the chosen slot. Outside it the buttons are drawn at the slots of the two quick spells.
void drawNewestQuickSpellMenu(int p, int column, int inBook, char isSkill, long id)
{
    if (!netPlayerIsLocal(p))
        return;
    int places[4] = {0, 471, 156, 316};
    PlayerGold *g = &player[p];
    int x = places[p] + 67;
    int y = 145;
    int dx = 0;
    int dy = 0;
    if (inBook) {
        x = 141;
        y = 249;
    }
    int moved = 0;
    if ((!gameControlPaused && !DLG_Active() && cameraFollows(gameCam) && !gamePause && !debugPauseMenuOn && !MC_Busy() && !engineTaskActive("jumpgate")
            && !hudNetWaiting) || interfaceOn) {
        int buttons = netLocalPad[p].buttons;
        if (buttons & 0x2000) {
            dx = 1;
            moved = 1;
        }
        if (buttons & 0x8000) {
            dx = -1;
            moved = 1;
        }
        if (buttons & 0x1000) {
            dy = -1;
            moved = 1;
        }
        if (buttons & 0x4000) {
            dy = 1;
            moved = 1;
        }
    }
    if (moved)
        netBlankControllerButtons(p, 3, spellButton1[p] | spellButton2[p]);
    if (dx || dy || inBook) {
        g->quickSpellShown = 30.0f;
        hudQuickSpellOn[p] = 1;
        g->quickSpellFade = 4;
    } else {
        hudQuickSpellOn[p] = 0;
    }
    if (g->quickSpellShown == 0.0f)
        g->quickSpellFade = -1;
    g->quickSpellShown -= 1.0f;
    quickSpellAlpha[p] += g->quickSpellFade * 4;
    if (quickSpellAlpha[p] > 128)
        quickSpellAlpha[p] = 128;
    else if (quickSpellAlpha[p] < 0)
        quickSpellAlpha[p] = 0;
    if (quickSpellAlpha[p] > 64 && p >= 2 && nmPlayers >= 4)
        hudBustCovered = 1;
    if (quickSpellAlpha[p] <= 0) {
        hudQuickSpellOn[p] = 0;
        return;
    }
    int box = -1;
    if (dx == 0 && dy == -1)
        box = 0;
    else if (dx == 1 && dy == -1)
        box = 1;
    else if (dx == 1 && dy == 0)
        box = 2;
    else if (dx == 1 && dy == 1)
        box = 3;
    else if (dx == 0 && dy == 1)
        box = 4;
    else if (dx == -1 && dy == 1)
        box = 5;
    else if (dx == -1 && dy == 0)
        box = 6;
    else if (dx == -1 && dy == -1)
        box = 7;
    if (curBoxOld[p] != box) {
        if (netPlayerIsLocal(p))
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_spell_high.anm"), 0, 1.0f);
    }
    curBoxOld[p] = box;
    char arrow[64];
    sprintf(arrow, "spellbookarrow%d.tex", box);
    if (box != -1 && !inBook)
        textureDrawColor((_texture *)lumpFindResource("hud.lmp", arrow), column * 320 + x - 24, y - 24, 7, SHADE(p));
    int width = 136;
    textureDrawColor((_texture *)spellBook.get(), column * 320 + (x - width / 2), y - 65, 6, SHADE(p));
    float open = evalHermite((float)quickSpellAlpha[p] * 0.0078125f, 0.0f, 1.0f, 0.0f, 0.0f);
    int radius = (int)(open * 60.0f);
    int inner = (int)(open * 33.0f);
    for (int angle = -16384; angle < 49152; angle += 8192) {
        PlayerSpells *spells = (PlayerSpells *)((char *)g + 12);
        int sx = x + (int)((float)radius * icos(angle)) + column * 320;
        int sy = y + (int)((float)radius * isin(angle));
        int slot = (angle + 16384) / 8192;
        _texture *icon;
        if (g->skillSlots[slot].skill != -1) {
            if (!strcmp(g->skillSlots[slot].name, "newstyle"))
                icon = skills[g->skillSlots[slot].skill]->getIcon();
            else
                icon = globalIcons[g->skillSlots[slot].skill];
            if (!icon)
                icon = (_texture *)emptySpell.get();
        } else {
            icon = (_texture *)emptySpell.get();
        }
        if (angle / 8192 + 2 == box) {
            textureDrawColor((_texture *)lumpFindResource("hud.lmp", "smallspelliconcorona.tex"), sx - 6, sy - 6, 7,
                    rgba(0x80, 0x80, 0x80, (int)(isin(drawFrameNm << 10) * 16.0f + 128.0f)));
            int red = (int)(isin(drawFrameNm << 10) * 16.0f + 239.0f) | (quickSpellAlpha[p] << 24);
            int green = (int)(isin(drawFrameNm << 10) * 16.0f + 239.0f) << 16;
            textureDrawColor(icon, sx, sy, 6, red | (green | ((int)(isin(drawFrameNm << 10) * 16.0f + 239.0f) << 8)));
        } else {
            textureDrawColor(icon, sx, sy, 6, SHADE(p));
        }
        if (!inBook) {
            fontStart(smallFont, 7, (quickSpellAlpha[p] << 24) | 0x323C3C, -1);
            int tx = x + (int)((float)inner * icos(angle));
            int ty = y + (int)((float)inner * isin(angle));
            int which = (angle + 16384) / 8192;
            for (int i = 0; i < 2; i++) {
                char button[16];
                if (i == 0)
                    sprintf(button, "%c", hudGetRemappedButtonIcon(p, 1));
                else
                    sprintf(button, "%c", hudGetRemappedButtonIcon(p, 2));
                if (spells->quickSpell[i] == which)
                    fontPrint(column * 320 + tx + 5, ty, button, 100000);
            }
            fontEnd();
        }
    }
    if (box != -1) {
        if (!inBook) {
            if (netLocalPad[p].pressed & spellButton1[p])
                msgHudAssignQuickSpell(p, 0, box);
            else if (netLocalPad[p].pressed & spellButton2[p])
                msgHudAssignQuickSpell(p, 1, box);
        } else if (netLocalPad[p].pressed & equipButton) {
            msgHudAssignSpellBookSpell(p, box, isSkill, id);
        }
        unsigned short *label;
        if (isFree(g->skillSlots[box].skill)) {
            label = textGetString("EmptySpellSlot");
        } else {
            char name[128];
            if (!strcmp(g->skillSlots[box].name, "newstyle"))
                sprintf(name, "%s", skills[g->skillSlots[box].skill]->name);
            else
                sprintf(name, "%s", g->skillSlots[box].name);
            strcat(name, "_name");
            label = textGetString(name);
        }
        fontStart(smallFont, 7, ((quickSpellAlpha[p] / 2) << 24) | 0x808080, -1);
        fontPrintCenteredu(column * 320 + x + 24, y + 87, label, 1000000);
        fontEnd();
    }
    if (inBook) {
        _texture *picture;
        if (isSkill == 1)
            picture = skills[id]->getIcon();
        else
            picture = globalIcons[37];
        if (picture)
            textureDrawColor(picture, column * 320 + 142, 248, 6, SHADE(p));
        if (box != -1 && inBook)
            textureDrawColor((_texture *)lumpFindResource("hud.lmp", arrow), column * 320 + x - 24, y - 24, 6, SHADE(p));
        textureDrawColor((_texture *)lumpFindResource("inventry.lmp", "spellbookparch.tex"), column * 320 + 57, 165, 6, SHADE(p));
    }
}
