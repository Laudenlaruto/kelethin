// amxGivePlayerRandomItem (main/amxGivePlayerItem), on its own.
#include "script.h"
#include "net.h"
#include "gameobject.h"
#include "inventory.h"

extern "C" char *strstr(const char *, const char *);

void playerRecomputeWeight(int p);
extern char levelName[];

// Gives each player an item by chance, and in the first orc cave a good sword besides, one for each difficulty; what he cannot carry lies down at his feet.
int amxGivePlayerRandomItem(__amx *amx, int *params)
{
    for (int i = 0; i < nmPlayers; i++) {
        item::description d;
        int worth = syncRand();
        worth = (int)(worth * gameItemTreasureRamp() * 0.015f);
        if (strstr(levelName + 0x51, "orccave1")) {
            if (gameDifficulty == 1) {
                item::create("shortsword+damageincrease75+weightmodifier-25+requiredlevel5+dexteritybonus5", &d, 0, 0);
                d.prefix = 18;
                d.suffix = 51;
            } else if (gameDifficulty == 2) {
                item::create("lightsword+damageincrease460+weightmodifier25+requiredlevel21+dexteritybonus10", &d, 0, 0);
                d.prefix = 51;
                d.suffix = 52;
            } else if (gameDifficulty == 3) {
                item::create("falchion+damageincrease350+requiredlevel33+dexteritybonus15", &d, 0, 0);
                d.prefix = 36;
                d.suffix = 53;
            }
            if (player[i].carry.weight + item::getWeight(&d) < player[i].carry.maxWeight) {
                addItemToInventory(i, &d, 1);
                playerRecomputeWeight(i);
            } else {
                new (blockAlloc(sizeof(ItemProp))) ItemProp(player[i].creature->pos, &d, 0);
            }
        }
        for (int k = 0; k < 10; k++) {
            if (item::createRandom(&d, worth, syncRand() & 1, -1, (int)worldDifficulty))
                break;
        }
        if (player[i].carry.weight + item::getWeight(&d) < player[i].carry.maxWeight) {
            addItemToInventory(i, &d, 1);
            playerRecomputeWeight(i);
        } else {
            new (blockAlloc(sizeof(ItemProp))) ItemProp(player[i].creature->pos, &d, 0);
        }
    }
    return 0;
}
