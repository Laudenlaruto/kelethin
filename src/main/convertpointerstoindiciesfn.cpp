// convertPointersToIndicies (unit main/convertPointersToIndicies): copies the player into the temporary save structure, turns
// the equipped item pointers into inventory indices (page * 1000 + slot) and packs the items.
#include "net.h"
#include "select.h"

void playerPrintPaperDoll(int p);
extern PlayerGold tempPlayerStruct[];

// The index of the item a pointer stands for (-1 = none).
static inline int indexOfItem(PlayerGold *pl, item::description *it)
{
    if (it == 0)
        return -1;
    for (int page = 0; page < 3; page++) {
        for (int k = 0; k < pl->pages[page].used; k++) {
            if (&pl->pages[page].slots[k] == it)
                return k + page * 1000;
        }
    }
    return -1;
}

// Copies the player into the save structure and turns its pointers into indices.
void convertPointersToIndicies(int p)
{
    playerPrintPaperDoll(p);
    tempPlayerStruct[p] = player[p];
    PlayerGold *tmp = &tempPlayerStruct[p];
    PlayerGold *pl = &player[p];
#ifdef FAYDARK_PC
    for (int i = 0; i < 16; i++)
        tmp->equipped[i].at = indexOfItem(pl, pl->equipped[i]);
    for (int i = 0; i < 2; i++)
        tmp->weaponSets[i].at = indexOfItem(pl, pl->weaponSets[i]);
    tmp->weaponSets[2].at = indexOfItem(pl, pl->weaponSets[2]);
#else
    for (int i = 0; i < 16; i++)
        tmp->equipped[i] = (item::description *)indexOfItem(pl, pl->equipped[i]);
    for (int i = 0; i < 2; i++)
        tmp->weaponSets[i] = (item::description *)indexOfItem(pl, pl->weaponSets[i]);
    tmp->weaponSets[2] = (item::description *)indexOfItem(pl, pl->weaponSets[2]);
#endif
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < tmp->pages[i].used; k++)
            item::pack(&tmp->pages[i].slots[k]);
    }
}

extern Point3 playerStartPos[];
extern Point3 playerChangeOldPos[];
extern short playerStartYaw[4];
extern short playerChangeOldYaw[4];
extern int playerStatus[];                  // per selection slot: 0 unused, 1 stays, 2 new, 3 loaded
extern signed char killPlayer;              // number of the player to remove, plus one
extern signed char MC_FrontEndImport;
extern int asyncMode;
extern int syncState;
extern int gamePause;
extern int saveCheckPointCount;
extern char particlesPaused;

void convertIndiciesToPointers(int i);
void removeItemFromInventory(int player, int index, int page, int flags);
int addItemToInventory(int player, item::description *item, int hint);
void playerInit(int player, int target, char *name, signed char hair, signed char hairColor, signed char beard, signed char skin, char *extra);
void padChangeIndex(int from, int to);
void debugClearStartMenu(void);
Point3 objectFindEmptySpot(Point3 at, int a, int b, char *found);

struct QuestLog {
    questStruct quests[64];
    int count;
};

// Quest items with this flag (bit 39) belong to the group, not to one player.
#define GROUP_ITEM (0x8000LL << 24)

// Takes over players that were loaded, added or removed in a menu. Exact only with convertPointersToIndicies defined above it, as in the
// original unit (the compiler then knows that the call can't throw: `beqz`/`bne` instead of `beqzl`/`bnel` at 0x2586f8 and 0x258f28).
void MC_CheckPlayerImportOrChange(void)
{
    int old = nmPlayers;
    int i;
    if (killPlayer) {
        for (int i = killPlayer - 1; i < nmPlayers - 1; i++) {
            convertPointersToIndicies(i + 1);
            player[i] = tempPlayerStruct[i + 1];
            convertIndiciesToPointers(i);
        }
        nmPlayers--;
        if (nmPlayers == 1)
            netNetworkMode = 0;
        killPlayer = 0;
        return;
    }
    if (asyncMode != 7)
        return;
    if (syncState == 7) {
        for (int i = 0; i < nmPlayers; i++) {
            playerStartPos[i] = playerChangeOldPos[i];
            playerStartYaw[i] = playerChangeOldYaw[i];
        }
        return;
    }
    if (syncState != 12)
        return;
    if (MC_FrontEndImport) {
        for (i = 0; i < nmPlayers; i++) {
            player[i] = tempPlayerStruct[i];
            player[i].creature = 0;
            convertIndiciesToPointers(i);
            strcpy(player[i].savedLevel, "None");
            PlayerGold::InventoryPage *page = &player[i].pages[2];
            for (int j = 0; j < page->used; j++) {
                if (page->slots[j].flags & GROUP_ITEM) {
                    removeItemFromInventory(i, j, 2, 0);
                    j--;
                }
            }
        }
    } else {
        int first = -1;
        Point3 own;
        nmPlayers = 0;
        for (i = 0; i < 4; i++) {
            if (playerStatus[i] && i < old) {
                first = i;
                break;
            }
        }
        for (i = 0; i < 4; i++) {
            if (playerStatus[i]) {
                if (i >= old || playerStatus[i] != 1) {
                    playerStartPos[nmPlayers] = objectFindEmptySpot(playerChangeOldPos[first], 20, 24, 0);
                    playerStartYaw[nmPlayers] = playerChangeOldYaw[first] + 8000;
                } else {
                    playerStartPos[nmPlayers] = playerChangeOldPos[i];
                    playerStartYaw[nmPlayers] = playerChangeOldYaw[i];
                }
                padChangeIndex(i, nmPlayers);
                nmPlayers++;
            }
        }
        int nmItems = 0;
        item::description items[100];
        PlayerGold::InventoryPage *page = &player[0].pages[2];
        for (i = 0; i < page->used; i++) {
            if (page->slots[i].flags & GROUP_ITEM)
                items[nmItems++] = page->slots[i];
        }
        QuestLog quests = *(QuestLog *)player[0].quests;
        char level[0x80];
        strcpy(level, player[0].savedLevel);
        Point3 pos = player[0].savedPos;
        for (i = 0; i < 4; i++) {
            if (playerStatus[i]) {
                int gaps = 0;
                int k = i - 1;
                while (k >= 0) {
                    if (playerStatus[k--] == 0)
                        gaps++;
                }
                int to = i - gaps;
                own = player[i].savedPos;
                if (playerStatus[i] == 3) {
                    player[to] = tempPlayerStruct[i];
                    player[to].creature = 0;
                    convertIndiciesToPointers(to);
                    player[to].savedPos = pos;
                } else if (playerStatus[i] == 2) {
                    playerInit(to, playerSelectInfo[i].target, playerSelectInfo[i].name, playerSelectInfo[i].hair, playerSelectInfo[i].hairColor,
                               playerSelectInfo[i].beard, playerSelectInfo[i].skin, playerSelectInfo[i].extra);
                    player[to].savedPos = pos;
                } else if (playerStatus[i] == 1) {
                    convertPointersToIndicies(i);
                    player[to] = tempPlayerStruct[i];
                    convertIndiciesToPointers(to);
                    player[to].creature = 0;
                    player[to].savedPos = own;
                }
                *(QuestLog *)player[to].quests = quests;
                strcpy(player[to].savedLevel, level);
            }
        }
        for (i = 0; i < nmPlayers; i++) {
            page = &player[i].pages[2];
            for (int j = 0; j < page->used; j++) {
                if (page->slots[j].flags & GROUP_ITEM) {
                    removeItemFromInventory(i, j, 2, 0);
                    j--;
                }
            }
            for (int j = 0; j < nmItems; j++)
                addItemToInventory(i, &items[j], 1);
        }
        debugClearStartMenu();
        gameCam->Reset(1, 0);
    }
    gamePause = 0;
    saveCheckPointCount = 1;
    particlesPaused = 0;
}
