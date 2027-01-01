// shopRun (main/ShopDaemon). In shopdaemon.cpp it compiles 261/264: its code depends on how much the compiler read
// before it, so it has its own file, with
// gameobject.h first (it then matches in every layout tried).
#include "gameobject.h"
#include "resource.h"
#include "net.h"
#include "item.h"
#include "pad.h"
#include "font.h"
#include "netlobby.h"
#include "inventory.h"
#include "texture.h"

void displayItems(int a, int p, screenStruct *s, int d);
void displayWeight(playerStruct *p, screenStruct *s);
void displayGold(playerStruct *p, screenStruct *s);
extern int padAcceptButton;
extern InventoryState shop[];           // each player's shop screen
extern int shopActiveFrame;
void mainMenu(int p, int who);
void doHelpfulMessage(int p, int who, screenStruct *s, int a, int b, item::description *d);
void shopUnpackToGrid(int p, int a, int b);
int inventoryPadFindButton(int buttons);
void msgHudSetPlayerBusy(char player, char busy);
int netGetLocalPlayerNm(int i);
void textureDrawBorder(int x, int y, int w, int h, int color, unsigned int flags, char *unused, int a, int b);
void shopKick(void);

// Runs one player's shop screen, as shopDraw draws it. While both players are on the menu (or alone) the shop is closed
// by the accept button; a player on the menu who presses accept on a button of another player's screen moves to that player's
// screen (shopUnpackToGrid); otherwise the choice is cleared, and when the other player is alive a hint tells to press accept.
void shopRun(int p)
{
    int i;
    shopActiveFrame = frameNm;
    screenStruct *s = (screenStruct *)&shop[p];
    int who = s->player;
    if (s->mode != 2) {
        playerStruct *pl = (playerStruct *)&player[who];
        displayGold(pl, s);
        displayWeight(pl, s);
    }
    switch (shop[p].mode) {
    case 3:
        doHelpfulMessage(p, who, s, -2, 0, 0);
        mainMenu(p, who);
        return;
    case 0:
        displayItems(p, who, s, 0);
        doHelpfulMessage(p, who, s, 0, 0, 0);
        break;
    case 1:
        displayItems(p, who, (screenStruct *)&inventory[p], 1);
        doHelpfulMessage(p, who, (screenStruct *)&inventory[p], 1, 0, 0);
        break;
    case 2: {
        int button = inventoryPadFindButton(padAcceptButton);
        if ((shop[0].mode == 2 && shop[1].mode == 2) || nmPlayers == 1) {
            msgHudSetPlayerBusy(netGetLocalPlayerNm(0), 0);
            shopKick();
        } else if (button != -1 && button != shop[p ^ 1].player) {
            if (shop[0].player != button && shop[1].player != button && button >= 0 && shop[p].player != button) {
                s->mode = 3;
                float still = 0.0f;
                s->scroll = 0;
                s->row = 0;
                s->column = 0;
                s->moveTime = still;
                s->move = 0;
                s->player = button;
                s->slide = still;
                s->rowY = 0;
                shopUnpackToGrid(button, p, 1);
            }
        } else {
            shop[p].player = -1;
            int alive = 0;
            for (i = 0; i < nmPlayers; i++) {
                int other = shop[p ^ 1].player;
                if (other >= 0 && player[other].hp > 0.0f) {
                    if (i != other && localNmPlayersAlive >= 2)
                        alive = 1;
                }
            }
            if (alive) {
                int x = s->x;
                int mid = x + s->width / 2;
                int y = (int)((float)s->height * 0.75f);
                unsigned short text[0x80];
                textureDrawBorder(x + 0x1E, y + 0x19, 0x10E, 0x33, 4, 0x80616369, 0, 0, 0);
                fontStart(defaultFont, 5, 0x80323C3C, -1);
                usprintf(text, textGetString("PressEnterShop"), 0, 0, 0, 0, 0, 0, 0, 0);
                fontPrintCenteredu(mid, y + 0x23, text, 250);
                fontEnd();
            }
        }
        break;
    }
    }
}
