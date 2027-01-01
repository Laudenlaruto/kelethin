// amxGivePlayerItem (main/amxGivePlayerItem), on its own.
#include "script.h"
#include "net.h"
#include "gameobject.h"
#include "inventory.h"

extern "C" int amx_GetAddr(__amx *amx, int addr, int **phys);
extern "C" int amx_GetString(char *out, int *in);

int playerGetFeatRank(int p, long long featId);
void playerRecomputeWeight(int p);
void equipItem(int p, item::description *item, int hand);

// Gives each player the item of this name, and with params[2] he puts it on; what he cannot carry lies down at his feet.
int amxGivePlayerItem(__amx *amx, int *params)
{
    char name[160];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    for (int i = 0; i < nmPlayers; i++) {
        item::description d;
        item::create(name, &d, -1, 0);
        float part = 1.0f;
        if (d.entry->armorKind == 8 && playerGetFeatRank(i, 0x10000))
            part = 0.5f;
        float weight = item::getWeight(&d) * part;
        if (player[i].carry.weight + weight < player[i].carry.maxWeight) {
            int slot = addItemToInventory(i, &d, 1);
            playerRecomputeWeight(i);
            if (params[2])
                equipItem(i, (item::description *)&player[i].pages[d.entry->category].slots[slot], 0);
        } else {
            new (blockAlloc(sizeof(ItemProp))) ItemProp(player[i].creature->pos, &d, 0);
        }
    }
    return 0;
}
