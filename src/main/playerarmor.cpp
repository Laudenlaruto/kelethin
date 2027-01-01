// main/Player's armour caches: their sizes (playerAllocateArmorCache) and what is asked for ahead (preCacheArmor),
// in a file of its own: in player.cpp it would change how the address of player[] is made in other functions.
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"
#include "armorpiece.h"

extern "C" char *strstr(const char *s, const char *sub);
extern "C" int strcmp(const char *a, const char *b);
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern "C" void *memset(void *dst, int c, __SIZE_TYPE__ n);
extern "C" char *strcpy(char *dst, const char *src);
extern char interfaceOn;
extern char *racePrefix[10];

inline int larger(int a, int b) { return a < b ? b : a; }

// Sizes the armour caches of player `p` for the race `race`: for each cache slot, the largest piece of equipment any item could
// put there, then a memAlloc block of that size for it.
void playerAllocateArmorCache(int p, int race)
{
    static int equipmentSlot2Cache[18] = {7, 8, 6, 9, 0, -1, -1, -1, -1, 2, 1, 3, 4, 5, -1, -1, -1, -1};  // .1137
    static char *armorName[10] = {"armor(body)", "armor(boots)", "armor(gloves)", "armor(helmet)",
        "armor(leggings)", "armor(quiver)", "armor(lefthand)", "armor(righthand)",
        "armor(righthand2)", "armor(shield)"};  // .1138
    int need[10];
    char buf[160];
    memset(need, 0, sizeof(need));
    for (int k = 0; item::itemTable[k].name; k++) {
        item::itemTableEntry *e = &item::itemTable[k];
        if (!e->texture)
            continue;
        int slot = equipmentSlot2Cache[e->armorKind];
        if (slot == -1)
            continue;
        if ((unsigned)(slot - 6) < 4)
            strcpy(buf, e->texture);
        else {
            if ((unsigned)(race - 6) < 2) {
                if (!strstr(e->texture, "cloth"))
                    continue;
            } else if (strstr(e->texture, "cloth"))
                continue;
            sprintf(buf, "%s_%s", racePrefix[race], e->texture);
        }
        while (buf[strlen(buf) - 1] >= '0' && buf[strlen(buf) - 1] <= '9')
            buf[strlen(buf) - 1] = 0;
        EqGroup *group = 0;
        if (cache_007CB770[slot][p].isWeapon) {
            for (int i = 0; i < nmWGroups; i++) {
                if (!strcmp(buf, wGroup[i].name)) {
                    group = &wGroup[i];
                    break;
                }
            }
        } else {
            for (int i = 0; i < nmEqGroups; i++) {
                if (!strcmp(buf, eqGroup[i].name)) {
                    group = &eqGroup[i];
                    break;
                }
            }
        }
        if (!group)
            continue;
        for (int j = 0; j < group->count; j += 2) {
            int bytes = ((group->entries[j].size + group->entries[j + 1].size) << 11) + 0x7FF & ~0x7FF;
            need[slot] = larger(need[slot], bytes);
        }
    }
    need[8] = larger(need[7], need[8]);
    for (int i = 0; i < 10; i++) {
        cache_007CB770[i][p].mem = memAlloc(need[i], armorName[i]);
        cache_007CB770[i][p].size = need[i];
        cache_007CB770[i][p].texIndex = race + 1;
        cache_007CB770[i][p].small = nmPlayers >= 2 || coreForceSmallCharacters;
    }
}

// Asks for the model and texture of every piece of equipment the player wears to be loaded into its armour cache, and
// returns whether one of them is not there yet.
int Player::preCacheArmor()
{
    _modelHeader *model = 0;
    _texture *tex = 0;
    int missing = 0;
    PlayerGold *g = &player[slot];
    for (int i = 0; i < 16; i++) {
        if (!g->equipped[i])
            continue;
        item::description *weapon = g->weaponSets[g->weaponSet];
        if (weapon && i == 3 && weapon->entry->weaponKind == 4)
            continue;
        item::description *d = g->equipped[i];
        item::itemTableEntry *e = d->entry;
        int kind = e->armorKind;
        if (kind == 8 || kind == 5 || kind == 6 || kind == 7)
            continue;
        if (!interfaceOn && (levelFlags & 0x10000000)) {
            if (kind == 2 || kind == 0 || kind == 3)
                continue;
        }
        switch (i) {
        case 4:
            cachePiece(&cache_007CB770[0][slot], g->texIndex, d, &model, &tex);
            break;
        case 10:
            cachePiece(&cache_007CB770[1][slot], g->texIndex, d, &model, &tex);
            break;
        case 9:
            cachePiece(&cache_007CB770[2][slot], g->texIndex, d, &model, &tex);
            break;
        case 11:
            cachePiece(&cache_007CB770[3][slot], g->texIndex, d, &model, &tex);
            break;
        case 12:
            cachePiece(&cache_007CB770[4][slot], g->texIndex, d, &model, &tex);
            break;
        case 13:
            cachePiece(&cache_007CB770[5][slot], g->texIndex, d, &model, &tex);
            break;
        case 3:
            cacheHandPiece(&cache_007CB770[9][slot], g->texIndex, d, &model, &tex);
            break;
        default:
            model = (_modelHeader *)item::globalItem[item::getProxyMeshId(d)].resource0;
            tex = (_texture *)item::globalItem[item::getProxyMeshId(d)].resource1;
            break;
        }
        if (!model || !tex)
            missing = 1;
    }
    return missing;
}
