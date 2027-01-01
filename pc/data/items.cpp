// Part of the data test, compiled like the game's code: the item tables through the game's own header.
extern "C" int strcmp(const char *, const char *);
#define RESOURCE_H              // not ready for 64 bits yet, and not needed here
#include "../../src/ptrint.h"
#include "../../src/main/item.h"

extern "C" int countItems(int named, int *odd)
{
    item::itemTableEntry *table = named ? item::namedItemTable : item::itemTable;
    int count = 0;
    for (; table[count].name; count++) {
        int length = 0;
        while (length < 200 && table[count].name[length])
            length++;
        if (length == 0 || length == 200 || table[count].weight < 0 || table[count].weight > 1000 || table[count].damageMin > table[count].damageMax)
            ++*odd;
    }
    return count;
}

extern "C" void changeItem(int what)
{
    static item::itemTableEntry before;
    item::itemTableEntry &x = item::itemTable[7];
    if (what == 3) {
        x = before;
        return;
    }
    before = x;
    if (what == 0)
        x.price ^= 1;
    else
        x.name = what == 1 ? item::itemTable[8].name : x.name + 1;
}

// The game's own variables that tables point to (OWN in tables.inc), for a program without the game's code
char globalSystem[0x200];
float soundSfxVolume;
