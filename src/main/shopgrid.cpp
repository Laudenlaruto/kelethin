// main/shopDaemon's shopInventoryGridRun, in a file of its own.
#include "net.h"
#include "item.h"
#include "pad.h"
#include "inventory.h"
#include "playerclass.h"
#include "texture.h"
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

extern int buySellVertSpacing;
extern int gameControlPaused;
extern struct pad netLocalPad[4];
extern struct pad zeroPad_007D03E8;     // a pad with nothing pressed
extern int shopDisableMouse[2];
extern int shopMouseDecay[2];
extern int hideAbilityAdjustMouse[2];
extern int sellMode[4];
extern char multiHelpMessageOn[4];
extern char helpMessageOn;
extern int padBackButton, padAcceptButton, infoButton, equipButton, dropButton;
extern InventoryState shop[];
extern _texture *rcursor;
extern int levelFlags;
extern int fullCount;
extern float maxDistance;
extern GameObject *itemToDestroy;
extern item::list shopList[3];
extern int shopMsgHandle;
struct Combine {                        // what a stone gives: its name, then the attributes for a weapon and for armour
    char *name;
    char *text[2];
};
extern Combine combineTable[];

extern "C" int strcmp(const char *a, const char *b);
extern "C" char *strstr(const char *a, const char *b);
extern "C" int sprintf(char *dst, const char *fmt, ...);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(struct AnimationHeader *h, GameObject *at, float volume);
int netPlayerIsLocal(int p);
int netSendMessage(int handle, unsigned char *buf, int len);
int playerGetFeatRank(int p, long long feat);
void playerRecomputeWeight(int p);
void playerRecomputeAbilityModifiers(void);
void playerPlaySound(int who, int sound);
unsigned short *textGetString(char *name);
void multiHudAddHelpMessage(int p, unsigned short *title, unsigned short *body, int side);
int hudRunYesNo(unsigned short *text, int width, int who, int x, int y);
void updateTaskBar(int p, screenStruct *s);
void shopRunMouseLogic(int p, int side, screenStruct *s, int last);
void doHelpfulMessage(int p, int who, screenStruct *s, int a, int b, item::description *d);
int itemEquipped(int p, item::description *d);
void msgEquipItem(int slot, item::description *d, int hand);
void msgUnequipItem(int slot, item::description *d);
void msgInventoryGridDropItem(int a, int b, char c, int d, int e, int f, int g);
void msgInvItemSetAttributes(int p, int page, char *text, item::description *d);
int shopItemSetAttributes(int p, int page, char *text, item::description *d);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
void objectIterateGrid(void (*f)(GameObject *));
void countItems(GameObject *o);


// One item at a time is on its way out of the inventory.
inline void setDropping(Player *p, int on) { p->dropping = on; }

#define MSG_WRITE(T, v) (*(T *)m = (v), m += sizeof(T))

// Tells the other players that a player buys the shop's item that matches `item`.
inline void msgShopBuy(char who, item::description *item)
{
    unsigned char msg[0x190];
    unsigned char *m = msg;
    item::description *found = 0;
    item::list *list = shopList;
    for (int l = 0; l < 3; l++, list++) {
        for (int i = 0; i < list->used; i++) {
            if (list->slots[i].compareToItem(item))
                found = &list->slots[i];
        }
    }
    if (found) {
        MSG_WRITE(signed char, 0);
        MSG_WRITE(signed char, who);
        MSG_WRITE(short, 0);
        MSG_WRITE(FILE_POINTER(item::description), found);
        netSendMessage(shopMsgHandle, msg, m - msg);
    }
}

// Tells the other players that a player sells the item `index` of an inventory page, from cell (d, e) of the grid.
inline void msgShopSell(int a, int b, char c, int d, int e, int f, int g)
{
    unsigned char buf[0x190];
    buf[0] = 1;
    buf[1] = a;
    *(short *)(buf + 2) = d;
    *(int *)(buf + 4) = b;
    *(short *)(buf + 8) = e;
    buf[10] = c;
    buf[11] = f;
    buf[12] = g;
    netSendMessage(shopMsgHandle, buf, 13);
}

inline void clearMenu(screenStruct *s)
{
    s->move = 0;
    s->rowY = 0;
    s->scroll = 0;
    s->row = 0;
    s->column = 0;
    s->moveTime = 0;
    s->slide = 0;
}

// Runs the item grid of a screen of player `p` for a frame. `mode`: 0 buying, 1 selling, 2 the inventory, 3 the inventory while a
// stone is chosen that is to be worked into the item picked next; `side` is the half of the screen. The cell under the mouse is what
// the buttons act on.
void shopInventoryGridRun(int p, int mode, int side, screenStruct *s)
{
    if (p < 0)
        return;
    PlayerGold *g = &player[p];
    struct pad *pd;
    if (gameControlPaused)
        pd = &zeroPad_007D03E8;
    else
        pd = &netLocalPad[p];
    int visible = s->rowY - buySellVertSpacing * 2;
    float offset = 0.0f;
    if (visible < 0)
        visible = 0;
    if (!shopDisableMouse[side] && !shopMouseDecay[side] && !hideAbilityAdjustMouse[side] && (pd->pressed & padBackButton)
            && !multiHelpMessageOn[p] && !helpMessageOn && !sellMode[side]) {
        if (netPlayerIsLocal(p))
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_back.anm"), 0, 1.0f);
        if (mode < 2) {
            shop[side].mode = 3;
            clearMenu((screenStruct *)&shop[side]);
            int line = shop[side].choice;
            shop[side].row = line;
            shop[side].rowY = line * 39;
        }
        statsScreen[side].rowY = 0;
        statsScreen[side].row = 0;
    }
    if (s->tab >= 4) {
        if (!statsScreen[side].move)
            updateTaskBar(p, s);
    } else {
        updateTaskBar(p, s);
    }
    if (!shopDisableMouse[side] && !shopMouseDecay[side] && !hideAbilityAdjustMouse[side])
        shopRunMouseLogic(p, side, s, s->tab == 5 ? 500 : 2239);
    int cellW = 32;
    int cellH = 34;
    int left = (int)(s->cursorX - (float)s->x - 17.0f);
    offset = 140 - (rcursor->height >> 1) - visible;
    int above = (int)(s->cursorY + offset + (float)s->scroll - 229.0f);
    int column = left / cellW;
    int row = above / cellH;
    if (above < 0)
        row = -1;
    if (left < -4)
        column = -4;
    int helped = 0;
    for (int r = 0; r < 75; r++) {
        for (int c = 0; c < 9; c++) {
            item::description *it;
            if (mode == 0)
                it = &((ItemGrid *)shopGrid)[side][s->tab].cell[c][r];
            else
                it = &((ItemGrid *)invGrid)[side][s->tab].cell[c][r];
            if (player[p].abilityPoints && s->tab == 5)
                continue;
            if (s->tab >= 3)
                continue;
            if (row != r || column != c)
                continue;
            if (!it->entry)
                continue;
            int hit[2];
            int many = 0;
            if (mode == 0 || mode == 1) {
                hit[0] = pd->pressed & infoButton;
                hit[1] = pd->repeat & infoButton;
            } else {
                hit[0] = pd->pressed & padAcceptButton;
                hit[1] = pd->repeat & padAcceptButton;
            }
            if (it->entry->armorKind == 8) {
                if (it->quantity > 20)
                    many = 1;
            } else if (it->quantity > 1) {
                many = 1;
            }
            if (mode == 0) {
                if (multiHelpMessageOn[p] || helpMessageOn)
                    continue;
                if (hit[many]) {
                    float scale = 1.0f;
                    if (it->entry->armorKind == 8 && playerGetFeatRank(p, 0x10000))
                        scale = 0.5f;
                    float weight = item::getWeight(it) * scale;
                    if (item::getValue(it) <= g->gold) {
                        if (player[p].pages[s->tab].used >= 64) {
                            if (netPlayerIsLocal(p))
                                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_nobuy.anm"), 0, 1.0f);
                        } else if (g->carry.weight + weight <= g->carry.maxWeight) {
                            if (netPlayerIsLocal(p))
                                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_buy.anm"), 0, 1.0f);
                            msgShopBuy(p, it);
                            playerRecomputeWeight(p);
                        } else {
                            if (netPlayerIsLocal(p))
                                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_nobuy.anm"), 0, 1.0f);
                            unsigned short *title = textGetString("CantHoldTitle");
                            multiHudAddHelpMessage(p, title, textGetString("CantHold"), side);
                            playerPlaySound(p, 0);
                        }
                    } else {
                        if (netPlayerIsLocal(p))
                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_nobuy.anm"), 0, 1.0f);
                        unsigned short *title = textGetString("CantBuyTitle");
                        multiHudAddHelpMessage(p, title, textGetString("CantBuy"), side);
                    }
                }
            } else if (mode == 1) {
                float value = (float)item::getValue(it);
                if (it->entry->armorKind == 8 || strstr(it->entry->name, "spear"))
                    value *= 20.0f;
                value /= (float)it->quantity;
                int pay = (int)(value * 0.2f);
                if (pay < 1)
                    pay = 1;
                if (hit[many] && s->moveTime == 0.0f)
                    sellMode[side] = 1;
                if (sellMode[side]) {
                    GridPage *page = &((ItemGrid *)invGrid)[side][s->tab];
                    int answer = 3;
                    if (it->flags & 0x4000000000LL) {
                        sellMode[side] = 0;
                        if (netPlayerIsLocal(p))
                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_nobuy.anm"), 0, 1.0f);
                        unsigned short *title = textGetString("CantSellTitle");
                        multiHudAddHelpMessage(p, title, textGetString("CantSell"), side);
                        return;
                    }
                    if (itemEquipped(p, &g->pages[s->tab].slots[page->cell[c][r].pad22])) {
                        int x = -160;
                        if (side == 1)
                            x = 160;
                        shopMouseDecay[side] = 100;
                        answer = hudRunYesNo(textGetString("AreYouSure"), -150, p, x, 0);
                        if (answer == 2) {
                        } else if (answer == 1) {
                            shopMouseDecay[side] = 0;
                            sellMode[side] = 0;
                        }
                    }
                    if (answer >= 2) {
                        shopMouseDecay[side] = 0;
                        if (netPlayerIsLocal(p))
                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_buy.anm"), 0, 1.0f);
                        if (it->entry) {
                            if (!((Player *)player[p].creature)->dropping) {
                                setDropping((Player *)player[p].creature, 1);
                                msgShopSell(p, it->pad22, it->entry->category, c, r, side, 1);
                            }
                        }
                        playerRecomputeWeight(p);
                        playerRecomputeAbilityModifiers();
                        sellMode[side] = 0;
                    }
                }
            } else if (mode == 2) {
                if (multiHelpMessageOn[p] || helpMessageOn)
                    continue;
                helped = 1;
                doHelpfulMessage(side, p, (screenStruct *)&inventory[side], 2, 0, it);
                if (s->moveTime == 0.0f) {
                    int drop = pd->pressed & dropButton;
                    if (many)
                        drop = pd->repeat & dropButton;
                    s->menuRow = 0;
                    s->chosen = it;
                    if (pd->pressed & equipButton) {
                        if (it->flags & 0x800000000LL) {
                            s->stone = it;
                            mode = 3;
                            s->combining = helped;
                            s->stoneColumn = c;
                            s->stoneRow = r;
                        } else {
                            ItemPage *pack = &g->pages[s->tab];
                            GridPage *page = &((ItemGrid *)invGrid)[side][s->tab];
                            item::description *own = &pack->slots[page->cell[c][r].pad22];
                            if (itemEquipped(p, own))
                                msgUnequipItem(p, own);
                            else
                                msgEquipItem(p, own, 0);
                        }
                    } else if (drop) {
                        if (it->flags & 0x4000000000LL) {
                            if (netPlayerIsLocal(p))
                                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_nobuy.anm"), 0, 1.0f);
                            unsigned short *title = textGetString("CantDropQuestTitle");
                            multiHudAddHelpMessage(p, title, textGetString("CantDropQuestBody"), side);
                            return;
                        }
                        GameObject *near[128];
                        int count = 0;
                        objectFindInBox(player[p].creature->pos - Point3(240.0f, 240.0f, 12000.0f), player[p].creature->pos + Point3(240.0f, 240.0f, 12000.0f), near, 128);
                        while (near[count])
                            count++;
                        fullCount = 0;
                        maxDistance = 0.0f;
                        itemToDestroy = 0;
                        objectIterateGrid(countItems);
                        if (levelFlags & 0x4000)
                            fullCount *= 4;
                        if (fullCount >= 128 && itemToDestroy) {
                            delete itemToDestroy;
                            itemToDestroy = 0;
                        }
                        if (count > 32) {
                            if (netPlayerIsLocal(p))
                                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_nobuy.anm"), 0, 1.0f);
                            unsigned short *title = textGetString("CantDropTitle");
                            multiHudAddHelpMessage(p, title, textGetString("CantDrop"), side);
                        } else if (it->entry) {
                            if (!((Player *)player[p].creature)->dropping) {
                                setDropping((Player *)player[p].creature, 1);
                                msgInventoryGridDropItem(p, it->pad22, it->entry->category, c, r, side, 0);
                            }
                        }
                    }
                }
            } else if (mode == 3) {
                if (multiHelpMessageOn[p] || helpMessageOn)
                    continue;
                helped = 1;
                doHelpfulMessage(side, p, (screenStruct *)&inventory[side], 3, 0, it);
                if (s->moveTime == 0.0f) {
                    GridPage *page = &((ItemGrid *)invGrid)[side][s->tab];
                    s->menuRow = 0;
                    s->chosen = it;
                    if (pd->pressed & equipButton) {
                        if (it->suffix == 0xFF && it->entry->armorKind != 8 && (it->entry->category == 0 || it->entry->category == 1)
                                && !(it->flags & 0x1000000)) {
                            char text[208];
                            int k;
                            for (k = 0; combineTable[k].name; k++) {
                                if (!strcmp(s->stone->entry->name, combineTable[k].name)) {
                                    if (!combineTable[k].text[it->entry->category]) {
                                        if (netPlayerIsLocal(p))
                                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_nobuy.anm"), 0, 1.0f);
                                        unsigned short *title = textGetString("CantCombineTitle");
                                        multiHudAddHelpMessage(p, title, textGetString("CantCombine"), side);
                                        return;
                                    }
                                    sprintf(text, "%s", combineTable[k].text[it->entry->category]);
                                    break;
                                }
                            }
                            if (!combineTable[k].name)
                                return;
                            int done = 0;
                            for (int i = 0; i < 75; i++) {
                                for (int j = 0; j < 9; j++) {
                                    if (page->cell[j][i].compareToItem(it))
                                        done = shopItemSetAttributes(p, s->tab, combineTable[k].text[it->entry->category], &page->cell[j][i]);
                                }
                            }
                            if (done)
                                msgInvItemSetAttributes(p, s->tab, combineTable[k].text[it->entry->category], &player[p].pages[s->tab].slots[it->pad22]);
                            if (!done)
                                return;
                            msgInventoryGridDropItem(p, s->stone->pad22, s->stone->entry->category, s->stoneColumn, s->stoneRow, side, 2);
                            mode = 2;
                            playerRecomputeWeight(p);
                            s->combining = 0;
                        } else {
                            if (it->suffix != 0xFF) {
                                unsigned short *title = textGetString("CantCombineTitle");
                                multiHudAddHelpMessage(p, title, textGetString("CantCombineMagic"), side);
                            } else {
                                unsigned short *title = textGetString("CantCombineTitle");
                                multiHudAddHelpMessage(p, title, textGetString("CantCombine"), side);
                            }
                            if (netPlayerIsLocal(p))
                                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_nobuy.anm"), 0, 1.0f);
                        }
                    }
                }
            }
        }
    }
    if (!helped && (mode == 2 || mode == 3))
        doHelpfulMessage(side, p, (screenStruct *)&inventory[side], mode, 0, 0);
}
