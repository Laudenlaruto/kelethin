// The inventory screen (unit main/inventoryLoad), as far as the code decompiled so far reads it.
#ifndef INVENTORY_H
#define INVENTORY_H

#include "item.h"

// The state of one player's inventory screen (0x74 bytes), indexed by player.
struct InventoryState {
    int x;                      // 0x00: the left edge of the screen: 0, or 0x140 for the right half
    int y;                      // 0x04: its top edge
    int width;                  // 0x08: 0x140 at start
    int height;                 // 0x0C: 0x1C0 at start
    char f10;                   // 0x10: set on the stats screen when an inventory screen is left (inventoryExit)
    char pad11[0x14 - 0x11];
    int move;                   // 0x14: where the cursor is moving (getMoveDir): 1 down, -1 up, 4 right, 2 left, 0 at rest
    int row;                    // 0x18: the line the cursor is on
    int column;                 // 0x1C: its column
    int columnX;                // 0x20: the cursor's place across, in pixels (column * the cell's width, and in between while it moves)
    int rowY;                   // 0x24: the cursor's place down, in pixels
    int scroll;                 // 0x28: how far the item grid (or the skill tree) is scrolled, in pixels
    int slideIn;                // 0x2C: the box slides in while it is set, else out (shopDrawInfoBox)
    int spellMenu;              // 0x30: the menu that puts a spell on the quick keys is open (skill tree); back closes it first
    int player;                 // 0x34: the player this screen belongs to, -1 for none
    int owner;                  // 0x38: the player it was last laid out for; stays when `player` is -1
    float moveTime;             // 0x3C: how much of the cursor's move is done, 0 to 1 (updateCursor)
    float slide;                // 0x40: how far the item's box has slid in, 0 to 1 (shopDrawInfoBox)
    float cursorX;              // 0x44: the mouse cursor (shopRunMouseLogic)
    float cursorY;              // 0x48
    int mode;                   // 0x4C: 0 shows its items, 2 is closed; in the shop 1 sells and 3 is the menu Buy/Sell; else what its menu chose
    int tab;                    // 0x50: the tab of the task bar: 0 to 2 the pages of items, 3 the stats, 4 the skill tree, 5 the quests
    int choice;                 // 0x54: what the menu Buy/Sell chose last, for the screens that follow
    int combining;              // 0x58: 1 while the stone is to be worked into another item; back ends it
    float f5C;                  // 0x5C: 0.2 at the start of the shop
    item::description *chosen;  // 0x60: the item the cursor was on last: the one its menu acts on
    item::description *stone;   // 0x64: the stone that is to be worked into another item (shopInventoryGridRun)
    int stoneColumn;            // 0x68: where it lies in the grid
    int stoneRow;               // 0x6C
    int menuRow;                // 0x70: the row the cursor goes to when a menu closes
};

struct GridPage {               // one page of a screen's item grid: 9 columns of 75 cells
    item::description cell[9][75];
};
typedef GridPage ItemGrid[3];   // a screen's item grid: a page for each category

struct playerStruct;            // PlayerGold (net.h defines it)
struct screenStruct : InventoryState {};    // InventoryState under the name retail's mangled functions give it (the shop and stats
                                            // screens share its start)

extern InventoryState inventory[];
extern InventoryState statsScreen[];
extern int nmPlayers;
extern int localNmPlayersAlive;
extern void *inventoryLump;             // the loaded inventory resources; 0 when the screen is not loaded
extern int inventoryDrawDelay;          // frames to wait before the screen is first run
extern char interfaceOn;

extern int inventoryLoadState;          // 0: not loaded, 2: loaded, else loading
extern void *invGrid;                   // the inventory's item grid, while the screen is loaded
extern void *shopGrid;

void inventoryRun(int player);
void inventoryExit(int screen, int p, int last);
void msgInventoryExit(int screen, int p, int last);
int inventoryPadFindButton(int buttons);
void inventoryUnpack(int p, int screen, bool noShop);
void invShutDown(int);
int inventoryLoad(void);
void textureReleaseCacheBuffer(void);
void coreStartLoading(void);
int queryInventoryItem(char *name, int player);
void removeItemFromInventory(int player, int index, int page, int drop);
int addItemToInventory(int player, item::description *item, int page);

#endif
