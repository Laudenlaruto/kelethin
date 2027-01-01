// Unit main/ShopDaemon.
extern int padBackButtonFontChar;
#include "resource.h"
#include "net.h"
#include "item.h"
#include "pad.h"
#include "font.h"
#include "inventory.h"
#include "texture.h"
#include "gameobject.h"

extern struct pad pad[4];
extern int drawFrameNm;
extern Font *defaultFont;
void fontStart(Font *font, int a, unsigned int color, int b);
void fontPrintCentered(int x, int y, char *text, int color);
void fontEnd();
extern Font *smallFont;
extern Font *mediumFont;
extern int padAcceptButtonFontChar;
unsigned short *textGetString(char *name);
void ustrcpy(unsigned short *dst, unsigned short *src);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g,
              float h);
void usprintf(unsigned short *dst, char *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
int fontPrintWrapCenteredu(int x, int y, unsigned short *text, int w, int a, int b, int c);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
void fontColor(unsigned int color, int a, int b);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void *lumpFindResource(char *lump, char *name);


void shopInventoryGridRun(int player, int d, int a, screenStruct *s);
void shopInventoryGridDraw(int player, int d, int a, screenStruct *s);
void shopBuy(char p, item::description *d);
void displayItems(int a, int p, screenStruct *s, int d);
void shopClipGridCoordinates(int *unused0, int *x, int *unused2, int *y);
int shopMouseOnHotSpot(screenStruct *s);
void shopDrawItemBitmapGlow(_texture *tex, int x, int y);

extern int shopRunning;

extern int shopMouseDecay[2];
extern int sellMode[4];
extern int gameNoDraw;
extern int gameControlPaused;
extern int gamePause;
extern char objectDrawEnable;
extern char floorDrawEnable;
void inventoryUnload(void);
void engineRemoveTask(void (*func)(void));
void shopFrame(void);
void hudNetWaitMsgReady(void);

extern item::list shopList[3];          // the shop's three item lists
extern int shopMsgHandle;
int netSendMessage(int handle, unsigned char *buf, int len);

#define MSG_WRITE(T, v) (*(T *)p = (v), p += sizeof(T))

void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags);

extern struct pad netLocalPad[4];

extern _texture *scaleTex[];            // the weight scale's bar, one per 14 percent
void fontPrint(int x, int y, char *text, int color);
void displayWeight(playerStruct *p, screenStruct *s);       // in isolated.cpp

extern "C" __SIZE_TYPE__ strlen(const char *s);

extern _texture *moneyTex[];            // the gold pile's picture, one per 100 gold (the 7th for everything above)
extern "C" int sprintf(char *dst, const char *fmt, ...);
int fontStringSize(Font *f, char *text, int arg);

extern char multiHelpMessageOn[4];
extern int shopDisableMouse[2];
extern int hideAbilityAdjustMouse[2];

// shopRunMouseLogic is in isolated.cpp.

extern "C" char *strstr(const char *a, const char *b);
void playerLogInventory(int p);
void inventoryGridDropItem(int p, int index, char page, int a, int b, int c, int d);

#define MSG_READ(T) (*(T *)(p += sizeof(T), p - sizeof(T)))

extern int fullCount;
extern float maxDistance;
extern GameObject *itemToDestroy;

extern int padAcceptButton;
extern int sellMode[4];
extern char helpMessageOn;
extern int shopRunning;
int soundPlaySequence(struct AnimationHeader *h, GameObject *at, float volume);

int getMoveDir(int p, int columns, int rows, screenStruct *s);
float evalHermite(float t, float p0, float p1, float m0, float m1);

extern InventoryState shop[];           // each player's shop screen
extern int shopActiveFrame;
void displayGold(playerStruct *p, screenStruct *s);
void mainMenu(int p, int who);
void doHelpfulMessage(int p, int who, screenStruct *s, int a, int b, item::description *d);
void shopDrawTaskBar(screenStruct *s);

extern _texture *marble;
extern _texture *bevel;
extern int shopIntro;
extern int startFrame;
void shopRun(int p);
void shopUnpackToGrid(int p, int a, int b);
void inventoryDrawPlayerColor(int p, int side, int c);
void textureDrawSuperColor(_texture *t, int x, int y, int a, unsigned int color, int x1, int y1, int x2, int y2, char flipU,
                           char flipV);

extern "C" float expf(float x);
void textureDrawColorSpecialHalo(_texture *tex, int x, int y, int z, unsigned int color, int a, int b, int c, int w, int h);

void objectAddToRunList(GameObject *o);
void shopRestock(void);

extern _texture *taskBar[];             // the task bar's tabs: the 6 pictures, then their 6 glowing ones
extern _texture *invHeader;
float isin(int a);
int inventoryPadFindButton(int buttons);
void msgHudSetPlayerBusy(char player, char busy);
int netGetLocalPlayerNm(int i);
void textureDrawBorder(int x, int y, int w, int h, int color, unsigned int flags, char *unused, int a, int b);
void shopKick(void);
void doHelpfulMessage(int p, int who, screenStruct *s, int a, int b, item::description *d);
void mainMenu(int p, int who);

extern int padBackButton;
extern _texture *rcursor, *lcursor;
extern "C" double sin(double x);
void resetMenu(screenStruct *s);

extern char shopPromptOK[4];     // the player's help bar has been drawn once
extern int drewHelpfulMessageHelpBar;
extern int infoButtonFontChar, equipButtonFontChar, dropButtonFontChar;
void textureSmoothBorder(int x, int y, int w, int h, int a, unsigned int color, int b, int c, int d);
int itemEquipped(int p, item::description *d);

// shopRun is in shoprun.cpp.

extern int itemInfoHeight[];            // per player: how many lines the info box of the picked item takes
extern _texture *tinyIcon[];            // the small icons; the 8th is the gold coin of the info box
void fontPrint(int x, int y, char *text, int color);
void fontScissor(int x1, int y1, int x2, int y2);
void displayItemStats(int p, int x, int y, item::description *d, int a, int b, int lines);

extern int iRandState;
extern int buySellVertSpacing;
extern int drewBitmap[4];               // per player: the mouse is over an item's bitmap this frame
extern "C" int sprintf(char *dst, const char *fmt, ...);
float isin(int angle);
int inventoryCheckWieldingStatus(int p, item::description *d);

extern int localRandState;
void textureDrawFloat(_texture *t, float x, float y, int z, unsigned int color, float sx, float sy);
void runStats(int column, int page);
void shopDrawItemBitmap(int column, screenStruct *s, float y, item::description *d, int col, int row, int inv);

// The messages of the shop: 0 a purchase (who, the item), 1 a sale (who, the grid slot and page of the item): the player is
// paid the item's value for its quantity (twenty times for arrows and spears, at least 1) and the slot is emptied.
void shopMsgCallback(unsigned char *p, int len)
{
    switch (MSG_READ(signed char)) {
    case 1: {
        int who = MSG_READ(signed char);
        int a = MSG_READ(short);
        int index = MSG_READ(int);
        int b = MSG_READ(short);
        int page = MSG_READ(signed char);
        int c = MSG_READ(signed char);
        int d = MSG_READ(signed char);
        playerLogInventory(who);
        PlayerGold *g = &player[who];
        PlayerGold::InventoryPage *pg = &player[who].pages[page];
        item::description *item = (item::description *)&pg->slots[index];
        float value = (float)item::getValue(item);
        if (item->entry->armorKind == 8 || strstr(item->entry->name, "spear"))
            value *= 20.0f;
        value /= (float)item->quantity;
        int pay = (int)(value * 0.2f);
        if (pay < 1)
            pay = 1;
        g->gold += pay;
        inventoryGridDropItem(who, index, page, a, b, c, d);
        break;
    }
    case 0: {
        int who = MSG_READ(signed char);
        MSG_READ(short);
        playerLogInventory(who);
        shopBuy(who, MSG_READ(FILE_POINTER(item::description)));
        break;
    }
    }
}

// Tells the other players that a player buys the shop's item that matches `item`.
void msgShopBuy(char who, item::description *item)
{
    unsigned char msg[0x190];
    unsigned char *p = msg;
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
        netSendMessage(shopMsgHandle, msg, p - msg);
    }
}

// Buys an item for the player when the gold covers its value.
void shopBuy(char p, item::description *d)
{
    PlayerGold *g = &player[p];
    if (!(g->gold < item::getValue(d))) {
        g->gold -= item::getValue(d);
        addItemToInventory(p, d, 1);
    }
}

// (player + n)->hp, not player[n].hp: the array form comes out as `mult` + `mflo` in some layouts (tools/fragile.py).
// The shop's task, every frame: loads the inventory resources first, then runs and draws the screens of one or two
// players on the marble backdrop, closes the screen of a dead player, ends the intro, and draws the front frame.
void shopFrame(void)
{
    if (!lumpQuery("inventry.lmp")) {
        inventoryLoad();
        if (lumpQuery("inventry.lmp"))
            shopUnpackToGrid(0, 0, 1);
        return;
    }
    if (nmPlayers == 1 || netNetworkMode) {
        shopRun(0);
        if (lumpQuery("inventry.lmp")) {
            for (int i = 0; i < 2; i++)
                textureDrawColor(marble, 0, i * marble->height + 0x6F, 0, 0x80808080);
        }
    } else if (nmPlayers >= 2 && netNetworkMode == 0) {
        shopRun(1);
        shopRun(0);
        if (shop[0].player >= 0 && (player + shop[0].player)->hp <= 0.0f)
            shop[shop[0].player].mode = 2;
        if (shop[1].player >= 0 && (player + shop[1].player)->hp <= 0.0f)
            shop[shop[1].player].mode = 2;
        if (lumpQuery("inventry.lmp")) {
            for (int i = 0; i < 2; i++)
                textureDrawColor(marble, 0, i * marble->height + 0x6F, 0, 0x80808080);
            if (shop[1].mode == 2) {
                inventoryDrawPlayerColor(shop[0].player, 0, 1);
            } else {
                inventoryDrawPlayerColor(shop[0].player, 0, 1);
                inventoryDrawPlayerColor(shop[1].player, 1, 1);
                for (int i = 0; i < 2; i++)
                    textureDrawColor(marble, 0x140, i * marble->height + 0x6F, 0, 0x80808080);
                textureDrawColor(bevel, 0x13A, 0, 1, 0x80808080);
            }
        }
    }
    shopIntro = drawFrameNm - startFrame == 0x14 ? 0 : shopIntro;
    if (nmPlayers == 1 || shop[1].mode == 2) {
        textureDrawColor((_texture *)lumpFindResource("shop.lmp", "front.tex"), 0x140, 0, 1, 0x80808080);
    } else if (shop[0].mode == 2) {
        textureDrawSuperColor((_texture *)lumpFindResource("shop.lmp", "front.tex"), 0, 0, 1, 0x80808080, 0, 0,
                              0x280, 0x1C0, 1, 0);
    }
}

// Moves the cursor of a screen's grid with the pad (getMoveDir: 1 and -1 are down and up, 4 and 2 right and left) as far as the `columns` by `rows` of the grid
// go. It glides from its cell (`column`, `row`) to the next one (moveTime goes up by 1/11 a frame, through evalHermite); its place in pixels (columnX, rowY) goes
// along, a cell being `columnWidth` by `rowHeight`, and the cell changes once it has been crossed, with a sound if `sound` is set. If it is not, the directions
// of the left stick are cleared first, so that only the d-pad moves it.
void updateCursor(int p, int columns, int rows, int columnWidth, int rowHeight, screenStruct *s, int sound)
{
    if (multiHelpMessageOn[p] || sellMode[p] || helpMessageOn)
        return;
    if (!sound) {
        netLocalPad[p].buttons &= 0xFFDFFFFF;
        netLocalPad[p].buttons &= 0xFFEFFFFF;
        netLocalPad[p].buttons &= 0xFF7FFFFF;
        netLocalPad[p].buttons &= 0xFFBFFFFF;
    }
    s->move = getMoveDir(p, columns, rows, s);
    if (columns > 0) {
        int dir = s->move;
        if (dir == -1) {
            if (s->row < 0)
                s->move = 0;
        } else if (dir == 1) {
            if (rows - 1 < s->row)
                s->move = 0;
        } else if (dir == 4) {
            if (columns < s->column + 1)
                s->move = 0;
        } else if (dir == 2) {
            if (s->column - 1 < 0)
                s->move = 0;
        }
    }
    if (s->move == -1 || s->move == 1) {
        s->moveTime += 0.09090909f;
        float h = evalHermite(s->moveTime, 0.0f, 1.0f, 0.0f, 0.0f);
        s->rowY = s->row * rowHeight + (int)((h + 0.01f) * (float)rowHeight * (float)s->move);
        if (s->rowY >= rowHeight * (s->row + 1) || s->rowY <= rowHeight * (s->row - 1)) {
            if (sound && netPlayerIsLocal(p))
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_browse.anm"), 0, 1.0f);
            int v = s->row + s->move;
            s->move = 0;
            s->moveTime = 0.0f;
            s->row = v;
            s->rowY = v * rowHeight;
        }
    } else if (columnWidth > 0 && (s->move == 4 || s->move == 2)) {
        s->moveTime += 0.09090909f;
        float h = evalHermite(s->moveTime, 0.0f, 1.0f, 0.0f, 0.0f);
        s->columnX = s->column * columnWidth + (int)((h + 0.01f) * (float)columnWidth * (float)(s->move - 3));
        if (s->columnX >= columnWidth * (s->column + 1) || s->columnX <= columnWidth * (s->column - 1)) {
            if (sound && netPlayerIsLocal(p))
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_browse.anm"), 0, 1.0f);
            int v = s->column + s->move - 3;
            s->move = 0;
            s->moveTime = 0.0f;
            s->column = v;
            s->columnX = v * columnWidth;
        }
    }
}

// Reads the pad for the shop's task bar (the tabs of the menu): the accept button picks the tab the mouse is over, left/right
// moves one tab (3 in the shop, 6 otherwise); a change clears the cursor and scroll state of the screen and of the stats
// screen and plays the tab sound for a local player.
void updateTaskBar(int p, screenStruct *s)
{
    if (multiHelpMessageOn[p] || sellMode[p] || helpMessageOn)
        return;
    int tabs = 6;
    if (shopRunning)
        tabs = 3;
    int hot = shopMouseOnHotSpot(s);
    if (netLocalPad[p].pressed & padAcceptButton) {
        if (hot >= 0) {
            pad[p].repeat = netLocalPad[p].repeat = 0;
            s->tab = hot;
            s->row = 0;
            s->column = 0;
            s->rowY = 0;
            s->scroll = 0;
            s->columnX = 0;
            if (netPlayerIsLocal(p))
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_tab.anm"), 0, 1.0f);
            statsScreen[p].rowY = 0;
            statsScreen[p].scroll = 0;
            statsScreen[p].row = 0;
            s->move = 0;
            return;
        }
    }
    if ((netLocalPad[p].repeat & 8) || (netLocalPad[p].repeat & 2)) {
        s->move = 0;
        if (s->tab > tabs - 2)
            return;
        s->tab = s->tab + 1;
        s->row = 0;
        s->column = 0;
        s->rowY = 0;
        s->scroll = 0;
        s->columnX = 0;
        s->spellMenu = 0;
        if (netPlayerIsLocal(p))
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_tab.anm"), 0, 1.0f);
        statsScreen[p].rowY = 0;
        statsScreen[p].scroll = 0;
        statsScreen[p].row = 0;
    } else if ((netLocalPad[p].repeat & 4) || (netLocalPad[p].repeat & 1)) {
        s->move = 0;
        if (s->tab <= 0)
            return;
        s->tab = s->tab - 1;
        s->row = 0;
        s->column = 0;
        s->rowY = 0;
        s->scroll = 0;
        s->columnX = 0;
        s->spellMenu = 0;
        if (netPlayerIsLocal(p))
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_tab.anm"), 0, 1.0f);
        statsScreen[p].rowY = 0;
        statsScreen[p].scroll = 0;
        statsScreen[p].row = 0;
    }
}

// The shop's Buy/Sell menu of one player: the task bar, the cursor, the button picture (top or bottom lit by the choice, `row`),
// "Buy" and "Sell" (the chosen one in the highlight colour; accept on it opens the shop's items screen (0) or the player's own
// (1)), back (play the sound and leave: mode 2), and the two cursors that swing around the button.
void mainMenu(int p, int who)
{
    screenStruct *s = (screenStruct *)&shop[p];
    shopDrawTaskBar(s);
    updateCursor(who, 0, 2, 0, 0x27, s, 1);
    s->choice = s->row;         // the choice, for the screens that follow
    if (s->row == 0)
        textureDrawColor((_texture *)lumpFindResource("shop.lmp", "buttontop.tex"), s->x + 0x42, 0xD2, 0, 0x80808080);
    else
        textureDrawColor((_texture *)lumpFindResource("shop.lmp", "buttonbottom.tex"), s->x + 0x42, 0xF8, 0, 0x80808080);
    int mid = s->x + s->width / 2;
    fontStart(defaultFont, 0, 0x80323C3C, -1);
    if (s->row == 0) {
        fontColor(0x8049616A, -1, 0);
        fontPrintCenteredu(mid, 0xCB, textGetString("Buy"), 1000000);
        if ((netLocalPad[who].pressed & padAcceptButton) && s->moveTime == 0.0f) {
            resetMenu(s);
            s->mode = 0;
        }
    } else {
        fontColor(0x80323C3C, -1, 0);
        fontPrintCenteredu(mid, 0xCB, textGetString("Buy"), 1000000);
    }
    if (s->row == 1) {
        fontColor(0x8049616A, -1, 0);
        fontPrintCenteredu(mid, 0xF3, textGetString("Sell"), 1000000);
        if ((netLocalPad[who].pressed & padAcceptButton) && s->moveTime == 0.0f) {
            inventoryUnpack(who, p, false);
            resetMenu(s);
            s->mode = 1;
        }
    } else {
        fontColor(0x80323C3C, -1, 0);
        fontPrintCenteredu(mid, 0xF3, textGetString("Sell"), 1000000);
    }
    if (!shopDisableMouse[p] && !shopMouseDecay[p] && (netLocalPad[who].pressed & padBackButton)) {
        if (netPlayerIsLocal(who))
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_back.anm"), 0, 1.0f);
        s->mode = 2;
    }
    fontEnd();
    if (s->mode == 3) {
        textureDrawColor((_texture *)lumpFindResource("shop.lmp", "buysell.tex"), s->x + 0x3C, 0xAE, 0, 0x80808080);
        int gap = 0;
        int swing = 0;
        if (language == 3) {
            gap = 6;
            swing = -5;
        } else if (language == 4) {
            gap = 5;
            swing = -3;
        } else if (language == 1) {
            gap = 9;
            swing = -3;
        }
        float rate = 0.1f;
        _texture *rc = rcursor;
        int left = mid - gap - rc->width;
        double amp = (double)(swing + 10);
        double phase = (double)who * 1.5;
        textureDrawColor(rc, left - (int)(amp * sin(phase + (double)((float)drawFrameNm * rate))) - 0x26, s->rowY + 0xCE, 1,
                         0x80808080);
        _texture *lc = lcursor;
        textureDrawColor(lc, mid + ((int)(amp * sin(phase + (double)((float)drawFrameNm * rate))) + gap + 0x2C), s->rowY + 0xCE, 1,
                         0x80808080);
    }
}

// Puts commas into a number written as digits ("1234567" -> "1,234,567"): one per group of three digits, made room for by
// shifting the tail of the string right.
void commaString(char *s)
{
    int len = strlen(s);
    int commas = (len - 1) / 3;
    int end = len + commas + 1;
    for (int i = 0; i < commas; i++) {
        if (len % 3)
            len = len % 3;
        else
            len = len / 2;
        for (int k = end; k >= len + i * 4; k--)
            s[k] = s[k - 1];
        (s + len)[i * 4] = ',';
    }
}

// Draws the gold: the pile of coins (bigger with more gold) and the amount with a comma every three digits, capped at
// 99999999, at the right edge of the screen.
void displayGold(playerStruct *p, screenStruct *s)
{
    char text[0x30];
    int pile = p->gold / 100;
    int size = 6;
    if (pile < 6)
        size = pile;
    _texture *tex = moneyTex[size];
    int lift = 0;
    if (tex->flags & 0x800)
        lift = 1;
    int y = lift + s->y + 0x26;
    textureDrawColor(tex, s->x + 0x116, y - tex->height, 1, 0x80808080);
    fontStart(smallFont, 1, 0x80323C3C, -1);
    if (p->gold > 99999999)
        p->gold = 99999999;
    sprintf(text, "%d", p->gold);
    commaString(text);
    fontPrint(s->x - fontStringSize(smallFont, text, 100000) + 0x113, s->y + 0x10, text, 100000);
    fontEnd();
}

// Draws one player's shop screen: the gold and the weight (not on the menus), then what the screen being shown has (the shop's
// items, the player's own, or the menu with its task bar), and the help message.
void shopDraw(int p)
{
    shopActiveFrame = frameNm;
    screenStruct *s = (screenStruct *)&shop[p];
    int who = s->player;
    if (s->mode != 2 && shop[p].mode != 3) {
        playerStruct *pl = (playerStruct *)&player[who];
        displayGold(pl, s);
        displayWeight(pl, s);
    }
    switch (shop[p].mode) {
    case 3:
        mainMenu(p, who);
        doHelpfulMessage(p, who, s, -2, 0, 0);
        shopDrawTaskBar(s);
        break;
    case 0:
        displayItems(p, who, s, 0);
        doHelpfulMessage(p, who, s, 0, 0, 0);
        break;
    case 1:
        displayItems(p, who, (screenStruct *)&inventory[p], 1);
        doHelpfulMessage(p, who, (screenStruct *)&inventory[p], 1, 0, 0);
        break;
    }
}

// The order of the stores is the one that gives retail's schedule (found with the permuter's hint on the store order).
// Closes the shop: the game is drawn and runs again, the camera goes back, and the shop's task stops. In a network game the
// players wait for each other before the pause is lifted.
void shopKick(void)
{
    int i;
    if (shopRunning) {
        gameNoDraw = shopRunning = 0;
        floorDrawEnable = 1;
        shopMouseDecay[0] = 0;
        objectDrawEnable = 1;
        shopMouseDecay[1] = 0;
        for (i = 3; i >= 0; i--)
            sellMode[i] = 0;
        gameControlPaused = 0x3C;
        interfaceOn = 0;
        gameCam->Pop();
        inventoryUnload();
        engineRemoveTask(shopFrame);
        if (netNetworkMode) {
            hudNetWaitMsgReady();
            return;
        }
        gamePause = 0;
    }
}

// The shop's keeper object: runs every frame, stocks the first list with arrows and the third with a healing potion, then
// restocks.
ShopDaemon::ShopDaemon(Point3 pos) : GameObject(pos, 0, 0)
{
    flags |= 0xB;
    lastRestock = frameNm;
    objectAddToRunList(this);
    item::list *list = shopList;
    item::create("arrows", list->slots, -1, 0);
    list->used = 1;
    list += 2;
    item::create("healingpotion", list->slots, -1, 0);
    list->used = 1;
    shopRestock();
}

// Restocks the shop every 0x79 frames.
void ShopDaemon::msg_run()
{
    if (drawFrameNm - lastRestock >= 0x79) {
        lastRestock = drawFrameNm;
        shopRestock();
    }
}

// shopStart is in shopstart.cpp.

// Stocks the three item lists with five random items of each of three price levels (half the first player's gold, all of it, and
// twice that); the first and the third list keep one entry from the start.
void shopRestock(void)
{
    int gold = player[0].gold;
    item::list *list = &shopList[0];
    list->used = 1;
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold / 2, i, 0);
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold, i, 0);
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold * 2, i, 0);
    list = &shopList[1];
    list->used = 0;
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold / 2, i, 1);
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold, i, 1);
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold * 2, i, 1);
    list = &shopList[2];
    list->used = 1;
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold / 2, i, 2);
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold, i, 2);
    for (int i = 0; i < 5; i++)
        item::createUniqueRandom(list, gold * 2, i, 2);
}

// (type_info::operator== returns bool and operator!= is inline, `!(*this == other)`: that is where the `xori v0,v0,1` before
// the branch comes from.)
// For every item lying about that is not marked: remembers the one farthest from the first player that is there (the second
// player when there is no first), to be destroyed when there are too many.
void countItems(GameObject *o)
{
    if (typeid(*o) != typeid(ItemProp))
        return;
    if (((ItemProp *)o)->contents.flags & 0x8000000000LL)
        return;
    fullCount++;
    Creature *c = player[0].creature;
    if (!c) {
        c = player[1].creature;
        if (!c)
            return;
    }
    Point3 *a = &c->pos;
    Point3 *b = &o->pos;
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    float d = sqrtf(dx * dx + dy * dy + dz * dz);
    if (maxDistance < d) {
        maxDistance = d;
        itemToDestroy = o;
    }
}

// Runs the item grid of a player's shop screen, and draws it when the player is a local one.
void displayItems(int a, int p, screenStruct *s, int d)
{
    shopInventoryGridRun(p, d, a, s);
    if (netPlayerIsLocal(p))
        shopInventoryGridDraw(p, d, a, s);
}

// Prints a help line at the bottom of the screen, over the help bar texture.
void printHelpMessage(unsigned short *text)
{
    fontStart(mediumFont, 7, 0x80464646, -1);
    fontPrintCenteredu(0x140, 0x19C, text, 1000000);
    fontEnd();
    textureDrawColor((_texture *)lumpFindResource("hud.lmp", "helpbar.tex"), 0, 0x19C, 7, 0x40808080);
}

// The help bar at the bottom of a player's shop screen: first the "press accept to enter the shop" hint when `showHint`,
// then the line that tells the buttons of the screen being shown (`mode`: -2 the menu, -1 leaving, 0 buying, 1 selling,
// 2 the player's items, 3 combining; the stats pages have their own), written with usprintf from the button characters, over
// a smooth border. Not drawn for a dead player, in the demo of a player that is not there, or once for a creature that is busy (flag 8).
void doHelpfulMessage(int p, int who, screenStruct *s, int mode, int showHint, item::description *item)
{
    unsigned short text[0x100];
    int draw = 1;
    if (s->combining == 0 && (unsigned)mode >= 2 && mode != -2)
        mode = 2;
    int off = 0;
    if (localNmPlayersAlive >= 2) {
        if (p == 0)
            off = -0xA0;
        else
            off = 0xA0;
    }
    if (showHint) {
        if (localNmPlayersAlive >= 3) {
            usprintf(text, textGetString("OtherEnter"), (float)padAcceptButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        } else if (p == 0) {
            usprintf(text, textGetString("Player1Enter"), (float)padAcceptButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        } else {
            usprintf(text, textGetString("Player2Enter"), (float)padAcceptButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        fontStart(mediumFont, 7, 0x80464646, -1);
        if (localNmPlayersAlive >= 2 && language != 0 && mode == 2 && s->tab < 3) {
            fontPrintWrapCenteredu(off + 0x140, 0x17E, text, 0x140, -100, 0x244, 0x1F);
        } else {
            for (unsigned short *c = text; *c; c++) {
                if (*c == 0xA)
                    *c = 0x20;
            }
            fontPrintWrapCenteredu(off + 0x140, 0x19C, text, 0x280, -100, 0x244, 0x15);
        }
        fontEnd();
        int w = fontStringSizeu(mediumFont, text, 1000000);
        textureSmoothBorder(off - w / 2 + 0x132, 0x19A, w + 0x1E, 0x1F, 6, 0x40808080, 0, 0, 0);
    }
    if (player[who].creature) {
        if (shopPromptOK[p] && who >= 0 && who < nmPlayers && !(player[who].creature->flags & 8)) {
            fontStart(mediumFont, 7, 0x80464646, -1);
            if (mode == -1) {
                usprintf(text, textGetString("AcceptExit"), (float)padAcceptButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            } else if (s->tab == 3 || s->tab == 4) {
                usprintf(text, textGetString("Back"), (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            } else if (s->tab == 5) {
                if (player[who].pointsSpent == 0) {
                    usprintf(text, textGetString("ChooseBack"), (float)padAcceptButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                } else if (s->spellMenu) {
                    usprintf(text, textGetString("SelectChooseDone"), 127.0f, 128.0f, 129.0f, 130.0f, (float)padAcceptButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f);
                } else {
                    usprintf(text, textGetString("SpellBookChooseDone"), (float)infoButtonFontChar, (float)padAcceptButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                }
            } else if (mode == -2) {
                usprintf(text, textGetString("ChooseDone"), (float)padAcceptButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            } else if (mode == 0) {
                usprintf(text, textGetString("BuyBack"), (float)infoButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            } else if (mode == 1) {
                usprintf(text, textGetString("SellBack"), (float)infoButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            } else if (mode == 2) {
                ItemPage *page = &player[who].pages[s->tab];
                if (item) {
                    item = &page->slots[item->pad22];
                    if (itemEquipped(who, item)) {
                        usprintf(text, textGetString("UnequipDropBack"), (float)equipButtonFontChar, (float)dropButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                    } else if (item->entry->flags2 & (1LL << 41)) {
                        usprintf(text, textGetString("DropBack"), (float)dropButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                    } else {
                        usprintf(text, textGetString("EquipDropBack"), (float)equipButtonFontChar, (float)dropButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                    }
                } else {
                    usprintf(text, textGetString("Back"), (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                }
            } else if (mode == 3) {
                if (item) {
                    if (s->combining)
                        usprintf(text, textGetString("CombineWith"), (float)equipButtonFontChar, (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                } else {
                    draw = 0;
                }
            }
            if (draw) {
                if (localNmPlayersAlive >= 2 && language != 0 && mode == 2 && s->tab < 3) {
                    fontPrintWrapCenteredu(off + 0x140, 0x17E, text, 0x140, -100, 0x244, 0x1F);
                } else {
                    for (unsigned short *c = text; *c; c++) {
                        if (*c == 0xA)
                            *c = 0x20;
                    }
                    fontPrintWrapCenteredu(off + 0x140, 0x19C, text, 0x280, -100, 0x244, 0x15);
                }
            }
            fontEnd();
        }
        if (drewHelpfulMessageHelpBar < drawFrameNm)
            drewHelpfulMessageHelpBar = 0;
        if (shopPromptOK[p] && draw) {
            int w = fontStringSizeu(mediumFont, text, 1000000);
            textureSmoothBorder(off - w / 2 + 0x132, 0x19A, w + 0x1E, 0x1F, 6, 0x40808080, 0, 0, 0);
            drewHelpfulMessageHelpBar = drawFrameNm;
        }
        shopPromptOK[p] = 1;
    }
}

// Lays the items of a player's inventory pages (or of the shop's lists) out on the screen's grid: the grid is emptied,
// then each item, in order, goes to the first place (rows from the top, then columns) where a block of its picture's size
// (32 by 34 pixel cells, 9 columns by 75 rows) is free; every cell of the block gets a copy of the item and its index in the list.
void shopUnpackToGrid(int p, int screen, int fromShop)
{
    if (p < 0)
        return;
    for (int pg = 0; pg < 3; pg++) {
        ItemPage *list = &player[p].pages[pg];
        GridPage *grid = &((ItemGrid *)invGrid)[screen][pg];
        if (fromShop) {
            grid = &((ItemGrid *)shopGrid)[screen][pg];
            list = &shopList[pg];
        }
        int count = list->used;
        for (int row = 0; row < 75; row++) {
            for (int col = 0; col < 9; col++) {
                grid->cell[col][row].pad22 = 0;
                grid->cell[col][row].entry = 0;
            }
        }
        for (int i = 0; i < count; i++) {
            int cw = 32;
            int ch = 34;
            int width, height;

            item::getPicSize(player[p].texIndex, &list->slots[i], &width, &height);
            list->slots[i].pad22 = i;
            int cols = width / cw + 1;
            int rows = (height - 6) / ch + 1;
            int row, col, fits;
            for (row = 0; row < 75; row++) {
                for (col = 0; col < 9; col++) {
                    fits = 1;
                    for (int r = 0; r < rows; r++) {
                        for (int c = 0; c < cols; c++) {
                            if (grid->cell[col + c][row + r].entry)
                                fits = 0;
                        }
                    }
                    if (!(col + cols < 10 && row + rows < 76))
                        fits = 0;
                    if (fits)
                        break;
                }
                if (fits)
                    break;
            }
            if (fits) {
                for (int r = 0; r < rows; r++) {
                    for (int c = 0; c < cols; c++) {
                        if (&list->slots[i]) {      // retail does test the address (0x1b70f0)
                            grid->cell[col + c][row + r] = list->slots[i];
                            grid->cell[col + c][row + r].pad22 = i;
                        }
                    }
                }
            }
        }
    }
}

// Puts the items of a screen's grid (the shop's when `fromShop` is set, else the inventory's) back into the player's inventory
// pages (or the shop's lists): every slot is emptied first, then each item of the grid that differs from the one before it is
// added.
void shopPackToList(int screen, int fromShop)
{
    int p = shop[screen].player;
    for (int i = 0; i < 64; i++) {
        for (int pg = 0; pg < 3; pg++)
            player[p].pages[pg].slots[i].entry = 0;
    }
    for (int pg = 0; pg < 3; pg++) {
        ItemPage *list = &player[p].pages[pg];
        item::description (*grid)[75] = ((ItemGrid *)invGrid)[screen][pg].cell;
        if (fromShop) {
            grid = ((ItemGrid *)shopGrid)[screen][pg].cell;
            list = &shopList[pg];
        }
        list->used = 0;
        for (int row = 0; row < 75; row++) {
            for (int col = 0; col < 9; col++) {
                item::description *d = &grid[col][row];
                if (d && d->entry && !(d - 1)->compareToItem(d))
                    addItemToInventory(p, d, 1);
            }
        }
    }
}

// Draws the info box of an item the cursor is on: the name (cut with "..." until it fits 0x11D pixels, printed wrapped in the
// quality's color), its value (what a sale pays when `sell` is set; with commas) beside the coin and the quantity when there
// are several, then the item's stats under it. `slide` moves the box in and out (the screen's `slide` goes 0..1 while `slideIn` is
// set); `y` below 0x106 puts it under the cursor.
void shopDrawInfoBox(int p, screenStruct *s, item::description *d, int sell, int c1, int c2, int unused, int y)
{
    char text[0x20];
    unsigned short name[0x100];
    unsigned short fit[0x100];
    int top, x;
    if (y < 0x106) {
        top = 0xE5;
        x = s->x + 0xA4;
    } else {
        top = 0x4E;
        x = s->x + 0xA3;
    }
    if (s->slideIn)
        s->slide += 0.09090909f;
    else
        s->slide -= 0.09090909f;
    if (s->slide < 0.0f)
        s->slide = 0.0f;
    else if (s->slide > 1.0f)
        s->slide = 1.0f;
    top -= (int)((evalHermite(s->slide, 0.0f, 1.0f, 0.0f, 0.0f) + 0.01f) * 96.0f);
    if (!d->entry)
        return;
    ustrcpy(name, item::getName(d, 1));
    int len = ustrlen(name);
    for (;;) {
        ustrcpy(fit, name);
        if (fontStringSizeu(smallFont, fit, 1000000) < 0x11D)
            break;
        len--;
        name[len] = '.';
        name[len + 1] = '.';
        name[len + 2] = '.';
        name[len + 3] = 0;
    }
    unsigned short *full = item::getName(d, 1);
    fontStart(smallFont, 6, 0x80000000 | (c1 | ((c1 << 16) | (c1 << 8))), -1);
    if (d->suffix != 0xFF)
        fontColor(0x805C2913, -1, 0);
    else if (d->flags & 0x2000000000LL)
        fontColor(0x80004444, -1, 0);
    int lines = fontPrintWrapCenteredu(x, top, full, 0xD8, -100, 0x244, 0x14) / 20;
    itemInfoHeight[p] += lines;
    top = top + lines * 22 - 22;
    fontEnd();
    fontStart(smallFont, 6, 0x80000000 | (c1 | ((c1 << 16) | (c1 << 8))), -1);
    fontScissor(0, top, 0x280, 0x197);
    float value = (float)item::getValue(d);
    if (sell) {
        if (d->entry->armorKind != 8 && !strstr(d->entry->name, "spear"))
            value /= (float)d->quantity;
        value *= 0.2f;
    }
    sprintf(text, "%d", (int)value);
    int dy = 0;
    if (d->entry->armorKind == 8)
        dy = -0x13;
    commaString(text);
    int ty = top + dy;
    if (d->entry->category != 2 && (d->flags & 0x100))
        fontPrint(x - 0x40, ty + 0x40, text, 100000);
    else
        fontPrint(x - 0x4A, ty + 0x2B, text, 100000);
    if (d->quantity >= 2) {
        sprintf(text, "x %d", d->quantity);
        fontPrintCentered(x, top + 0x14, text, 10000);
    }
    fontEnd();
    if (d->entry->category != 2 && (d->flags & 0x100))
        textureDrawSuperColor(tinyIcon[7], x - 0x55, ty + 0x44, 6, 0x80000000 | (c2 | ((c2 << 16) | (c2 << 8))), 0, 0x5C, 0x27F, 0x1BF, 0, 0);
    else
        textureDrawSuperColor(tinyIcon[7], x - 0x5F, ty + 0x2F, 6, 0x80000000 | (c2 | ((c2 << 16) | (c2 << 8))), 0, 0x5C, 0x27F, 0x1BF, 0, 0);
    displayItemStats(p, x, top + 0x17, d, c2, c1, lines);
}

// Draws the bitmap of one item of the grid at row `row`, column `col`: the backdrop strips every third column of the odd rows,
// a frame for the picked or worn item (green when it is worn, blue when it is wielded) and the item's picture, which glows
// while the mouse is over it. An item that continues the one before it in the grid (the same item) draws nothing of its own.
void shopDrawItemBitmap(int column, screenStruct *s, float y, item::description *d, int col, int row, int inv)
{
    int x0, y0, x1, y1;
    int owner = s->player;
    ItemPage *list = &player[owner].pages[s->tab];
    GridPage *grid = &((ItemGrid *)invGrid)[column][s->tab];
    if (inv) {
        list = &shopList[s->tab];
        grid = &((ItemGrid *)shopGrid)[column][s->tab];
    }
    int w = 0x20;
    int h = 0x22;
    int off = col << 5;
    _texture *pic = 0;
    int picW = 0;
    int picH = 0;
    if (d->entry) {
        pic = (_texture *)item::getPic(player[owner].texIndex, d);
        picW = pic->width;
        picH = pic->height;
        w = (picW / w + 1) * w;
        h = ((picH - 6) / h + 1) * h;
    }
    int top = (int)(y - 24.0f);
    int xx = off + 0xE;
    x0 = xx + s->x + 1;
    y0 = top;
    x1 = xx + s->x + 0x21;
    y1 = top + 1;
    shopClipGridCoordinates(&x0, &y0, &x1, &y1);
    grid->cell[col][row].compareToItem(&grid->cell[col][row - 1]);
    int x = x0 + 0x20;
    x1 = x + 1;
    y1 = top + buySellVertSpacing;
    y0 = top;
    x0 = x;
    shopClipGridCoordinates(&x0, &y0, &x1, &y1);
    grid->cell[col][row].compareToItem(&grid->cell[col + 1][row]);
    xx = off + 0xE;
    x0 = xx + s->x + 1;
    y0 = top;
    x1 = xx + s->x + 0x21;
    y1 = top + 1;
    if (col % 3 == 0 && ((row - 1) & 1)) {
        char name[0x20];
        iRandState = col * 12012 + row * 0x3CC5B + owner * 0x352927;
        iRandState = iRandState * 0x19660D + 0x3C6EF35F;
        sprintf(name, "inventrybox%d.tex", ((unsigned)iRandState >> 16) % 3 + 1);
        textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", name), x0, y0, 0, 0x80808080, 0, 0x69, 0x280, 0x200, 0, 0);
        if (col == 6)
            textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "inventryboxend.tex"), x0 + 0x60, y0, 0, 0x80808080, 0, 0x69, 0x280, 0x200, 0, 0);
    }
    if (d->entry) {
        int first = 1;
        if (row) {
            int same = grid->cell[col][row - 1].compareToItem(d);
            first = same == 0;
        }
        if (col && grid->cell[col - 1][row].compareToItem(d))
            first = 0;
        int glow = 0x80;
        char over = 0;
        int dx = (w >> 1) - picW / 2;
        int dy = (h - picH) / 2 + 6;
        int by = (int)(y - 30.0f);
        y1 = s->x + off + 0x11;
        x1 = by + 9;
        y0 = s->x + w;
        y0 += off + 0xF;
        x0 = x1 + h - 2;
        shopClipGridCoordinates(&y1, &x1, &y0, &x0);
        if ((float)y1 <= s->cursorX && s->cursorX <= (float)(y0 + 2) && (float)(x1 - 4) <= s->cursorY && s->cursorY <= (float)(x0 - 2)) {
            drewBitmap[owner] = 1;
            over = 1;
            glow = (int)(isin(drawFrameNm << 10) * 32.0f + 140.0f);
        }
        int px = s->x + (dx + off) + 0xF;
        int py = dy + (int)(y - 30.0f);
        if (!itemEquipped(owner, &list->slots[grid->cell[col][row].pad22])) {
            int status = inventoryCheckWieldingStatus(owner, d);
            if (first) {
                if (status)
                    rectangleDraw(y1, x1, y0, x0, 1, 0x20000080);
                else
                    rectangleDraw(y1, x1, y0, x0, 1, 0x20445558);
                textureDrawSuperColor(pic, px, py, 5, 0x80000000 | (glow | ((glow << 16) | (glow << 8))), 0, 0x66, 0x280, 0x258, 0, 0);
                if (over)
                    shopDrawItemBitmapGlow(pic, px, py);
            }
        } else if (first) {
            rectangleDraw(y1, x1, y0, x0, 1, 0x20008000);
            textureDrawSuperColor(pic, px, py, 5, 0x80000000 | (glow | ((glow << 16) | (glow << 8))), 0, 0x66, 0x280, 0x258, 0, 0);
            if (over)
                shopDrawItemBitmapGlow(pic, px, py);
        }
    }
}

void shopClipGridCoordinates(int *unused0, int *x, int *unused2, int *y)
{
    if (*x < 0x69) *x = 0x69;
    if (*y < 0x69) *y = 0x69;
    if (*x >= 0x259) *x = 0x258;
    if (*y >= 0x259) *y = 0x258;
}

// Draws a vertical gradient from line y0 to line y1: one line of the rectangle between x0 and x1 per step, its alpha going
// from 0 towards 128 over the lines (lines above 0x5D are skipped).
void shopDrawGradient(int x0, int y0, int x1, int y1)
{
    int step = 1;
    if (y1 < y0)
        step = -1;
    float per = 128.0f / (float)(y1 - y0);
    float alpha = 0.0f;
    while (y0 != y1) {
        alpha += per * (float)step;
        if (alpha > 128.0f)
            alpha = 128.0f;
        if (alpha < 0.0f)
            alpha = 0.0f;
        if (y0 >= 0x5D)
            rectangleDraw(x0, y0, x1, y0 + 1, 4, (int)alpha << 24);
        if (y0 != y1)
            y0 += step;
    }
}

// The task bar of the shop screens: the tab of the screen being shown, drawn over its glowing twin whose alpha pulses with the
// frame, over the header.
void shopDrawTaskBar(screenStruct *s)
{
    if (shopRunning) {
        char *names[6] = {"tabweapons.tex", "tabarmor.tex", "tabmagic.tex", "tabweaponglow.tex", "tabarmorglow.tex", "tabmagicglow.tex"};
        int xs[3] = {97, 142, 188};         // where the shop's three tabs stand
        _texture *glow = (_texture *)lumpFindResource("shop.lmp", names[s->tab + 3]);
        int alpha = (int)(isin(drawFrameNm << 10) * 32.0f + 132.0f);
        textureDrawColor(glow, s->x + xs[s->tab], 0x3B, 0, (alpha << 24) | 0x808080);
        textureDrawColor((_texture *)lumpFindResource("shop.lmp", names[s->tab]), s->x, 0x30, 0, 0x80808080);
        textureDrawColor(invHeader, s->x, 0, 0, 0x80808080);
    } else {
        int xs[6] = {27, 72, 118, 165, 211, 256};       // and the six of the inventory
        int alpha = (int)(isin(drawFrameNm << 10) * 32.0f + 132.0f);
        textureDrawColor(taskBar[s->tab + 6], s->x + xs[s->tab], 0x3B, 0, (alpha << 24) | 0x808080);
        textureDrawColor(taskBar[s->tab], s->x, 0x30, 0, 0x80808080);
    }
}

// Draws one column of the shop (`inv` 0) or of the inventory screen (`inv` 1): the mouse cursor (with the picked item under
// it), then by the screen's page the stats or the grid of items, whose rows are drawn from the scroll position `scroll` with a
// fade at the bottom; the item under the cursor gets its info box.
void shopInventoryGridDraw(int p, int inv, int column, screenStruct *s)
{
    if (p < 0)
        return;
    buySellVertSpacing = 0x22;
    localRandState = p * 0xE171F;
    for (int i = 0; i < 4; i++)
        itemInfoHeight[i] = 0;
    int visible = s->rowY - buySellVertSpacing * 2;
    hideAbilityAdjustMouse[column] = 0;
    if (visible < 0)
        visible = 0;
    if (player[p].abilityPoints != 0 && s->tab == 5)
        hideAbilityAdjustMouse[column] = 1;
    if (multiHelpMessageOn[p])
        shopDisableMouse[column] = 1;
    if (!shopDisableMouse[column] && !shopMouseDecay[column] && !hideAbilityAdjustMouse[column]) {
        if (s->combining == 0) {
            textureDrawFloat((_texture *)lumpFindResource("inventry.lmp", "mousecursor.tex"), s->cursorX, s->cursorY, 7,
                    0x80808080, 1.0f, 1.0f);
            textureDrawFloat((_texture *)lumpFindResource("inventry.lmp", "mousecursor.tex"), s->cursorX, s->cursorY + 3.0f, 7,
                    0x34000000, 1.0f, 1.0f);
        } else {
            textureDrawFloat((_texture *)lumpFindResource("inventry.lmp", "mousecursor2.tex"), s->cursorX, s->cursorY, 7,
                    0x80808080, 1.0f, 1.0f);
            textureDrawFloat((_texture *)lumpFindResource("inventry.lmp", "mousecursor2.tex"), s->cursorX, s->cursorY + 3.0f, 7,
                    0x34000000, 1.0f, 1.0f);
            if (s->combining) {
                _texture *pic = (_texture *)item::getPic(player[p].texIndex, s->stone);
                textureDrawColor(pic, (int)(s->cursorX + 22.0f), (int)(s->cursorY + 22.0f), 7, 0x80808080);
                textureDrawColor(pic, (int)(s->cursorX + 22.0f), (int)(s->cursorY + 25.0f), 7, 0x34000000);
            }
        }
    }
    shopDisableMouse[column] = 0;
    if (shopMouseDecay[column] > 0)
        shopMouseDecay[column]--;
    if (s->spellMenu == 1)
        shopDisableMouse[column] = s->spellMenu;
    if (s->tab == 3) {
        runStats(column, 0);
    } else if (s->tab == 4) {
        runStats(column, 1);
    } else if (s->tab == 5) {
        if (player[p].pointsSpent == 0)
            runStats(column, 2);
        else
            runStats(column, 3);
    } else {
        int w = 32;
        int cx = (int)(s->cursorX - (float)s->x - 17.0f);
        int hoverCol = cx / w;
        float y = (float)(-(rcursor->height >> 1) - visible + 0x8C);
        int cy = (int)(s->cursorY + y + (float)s->scroll - 229.0f);
        int hoverRow = cy / 34;
        if (cy < 0)
            hoverRow = -1;
        if (cx < -4)
            hoverCol = -4;
        shopDrawGradient(s->x + 0xF, 0x19D, s->x + 0x131, 0x1DE);
        textureDrawColor((_texture *)lumpFindResource("inventry.lmp", "inventoryunderbar.tex"), column * 0x140, 0x62, 5, 0x80808080);
        iRandState = p * 0x3184B3;
        for (int row = 0; row < 0x4B; row++) {
            for (int c = 0; c < 9; c++) {
                item::description *d;
                if (inv == 0)
                    d = &((ItemGrid *)shopGrid)[column][s->tab].cell[c][row];
                else
                    d = &((ItemGrid *)invGrid)[column][s->tab].cell[c][row];
                y = (float)(-(rcursor->height >> 1) - visible + buySellVertSpacing * row + 0x8C);
                y -= (float)s->scroll;
                if (y < 475.0f && y > -50.0f) {
                    if (hoverRow == row && hoverCol == c)
                        shopDrawInfoBox(p, s, d, inv, 0x46, 0x80, (int)s->cursorX, (int)(s->cursorY + 32.0f));
                    if (inv == 0)
                        shopDrawItemBitmap(column, s, y, d, c, row, 1);
                    else
                        shopDrawItemBitmap(column, s, y, d, c, row, 0);
                }
            }
        }
    }
    shopDrawTaskBar(s);
}

// Which hot spot of the shop's row of buttons (3 in the shop, 6 otherwise) the mouse is over; -1 outside the row.
int shopMouseOnHotSpot(screenStruct *s)
{
    int y = (int)s->cursorY;
    int x = (int)(s->cursorX - (float)s->x);
    int first = 0x10;
    if (shopRunning)
        first = 0x5B;
    int row = -1;
    if (y < 0x62) {
        row = (x - first) / 47;
        if (row < 0)
            row = 0;
        if (shopRunning) {
            if (row >= 3)
                row = 2;
        } else if (row >= 6) {
            row = 5;
        }
    }
    return row;
}

// Draws the halo of a picked up item over its bitmap: a 10 by 10 field of halo sprites around (x, y), the alpha of each falling
// off with its distance from the middle.
void shopDrawItemBitmapGlow(_texture *tex, int x, int y)
{
    for (int dy = -5; dy < 5; dy++) {
        for (int dx = -5; dx < 5; dx++) {
            int d = (int)sqrtf((float)(dy * dy + dx * dx));
            int alpha = (int)(expf((float)(-d * d) * 0.064f) * 13.723);
            if (alpha > 255)
                alpha = 255;
            if (alpha < 0)
                alpha = 0;
            textureDrawColorSpecialHalo(tex, x + dx, y + dy, 5, (alpha << 8) | 0x80000000, 0x32, 0, 0x66, 0x280, 0x258);
        }
    }
}
