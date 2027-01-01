// convertIndiciesToPointers (unit main/convertPointersToIndicies): turns the inventory indices a saved player holds back into
// pointers to the items (page * 1000 + slot), unpacking the items on the way.
#include "../ptrint.h"
#include "net.h"

void playerPrintPaperDoll(int p);

// The item an index stands for (-1 = none).
static inline item::description *itemOfIndex(PlayerGold *pl, int idx)
{
    if (idx == -1)
        return 0;
    for (int page = 0; page < 3; page++) {
        for (int k = 0; k < pl->pages[page].used; k++) {
            if (k + page * 1000 == idx)
                return &pl->pages[page].slots[k];
        }
    }
    return 0;
}

void convertIndiciesToPointers(int p)
{
    PlayerGold *pl = &player[p];
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < pl->pages[i].used; k++)
            item::unpack(&pl->pages[i].slots[k]);
    }
    for (int i = 0; i < 16; i++)
        pl->equipped[i] = itemOfIndex(pl, FILE_OFFSET(pl->equipped[i]));
    for (int i = 0; i < 2; i++)
        pl->weaponSets[i] = itemOfIndex(pl, FILE_OFFSET(pl->weaponSets[i]));
    pl->weaponSets[2] = itemOfIndex(pl, FILE_OFFSET(pl->weaponSets[2]));
    playerPrintPaperDoll(p);
}
