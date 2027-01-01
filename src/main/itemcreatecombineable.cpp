// item::createRandomCombineableItem (main/item), on its own.
#include "gameobject.h"
#include "creature.h"

// Makes a combineable item, one of `kind` if it is named, that is neither above maxLevel nor below what the difficulty asks for.
int item::createRandomCombineableItem(description *d, short maxLevel, char *kind)
{
    int least = -1;
    int sort = 2;
    if (gameDifficulty == 3)
        least = 27;
    if (gameDifficulty == 2)
        least = 17;
    int n = 0;
    if (!kind) {
        for (int i = 0; itemTable[i].name; i++) {
            if (itemTable[i].flags2 & 0x10000)
                continue;
            if (itemTable[i].category != sort)
                continue;
            if (!(itemTable[i].flags2 & (0x8000LL << 20)))
                continue;
            if (itemTable[i].level > maxLevel || itemTable[i].level < least)
                continue;
            n++;
        }
    } else {
        for (int i = 0; itemTable[i].name; i++) {
            if (itemTable[i].category != sort)
                continue;
            if (!(itemTable[i].flags2 & (0x8000LL << 20)))
                continue;
            if (strcmp(itemTable[i].texture, kind) != 0)
                continue;
            if (itemTable[i].level > maxLevel || itemTable[i].level < least)
                continue;
            n++;
        }
    }
    if (!n)
        return 0;
    description made;
    int pick = syncRand() % n;
    for (int i = 0;; i++) {
        if (!kind) {
            if (itemTable[i].flags2 & 0x10000)
                continue;
            if (itemTable[i].category != sort)
                continue;
            if (!(itemTable[i].flags2 & (0x8000LL << 20)))
                continue;
            if (itemTable[i].level > maxLevel || itemTable[i].level < least)
                continue;
            pick--;
            if (pick >= 0)
                continue;
            char name[256];
            strcpy(name, itemTable[i].name);
            create(name, &made, -1, 0);
            *d = made;
            break;
        } else {
            if (itemTable[i].category != sort)
                continue;
            if (!(itemTable[i].flags2 & (0x8000LL << 20)))
                continue;
            if (strcmp(itemTable[i].texture, kind) != 0)
                continue;
            if (itemTable[i].level > maxLevel || itemTable[i].level < least)
                continue;
            pick--;
            if (pick >= 0)
                continue;
            char name[256];
            strcpy(name, itemTable[i].name);
            create(name, &made, -1, 0);
            *d = made;
            break;
        }
    }
    int extra = (d->entry->flags2 >> 11) & 0x1F;
    if (extra > 0)
        extra = syncRand() % extra;
    d->flags = (d->flags & ~0xF800) | (extra << 11);
    return 1;
}
