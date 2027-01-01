// item::createNamedRandom (main/item), on its own.
#include "gameobject.h"
#include "creature.h"
#include "net.h"

// Gives an item the magic `type`, in place of what it has of it or in a free place.
inline void setAttribute(item::description *d, int type, int value, int v1, int v2)
{
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == -1 || d->attributes[i].type == type) {
            item::attribute *a = &d->attributes[i];
            d->attributes[i].type = type;
            d->attributes[i].value = value;
            d->attributes[i].v1 = v1;
            a->v2 = v2;
            break;
        }
    }
}

// Makes one of the named items that the party can meet: of ten, the dearest that costs at most `maxValue`; what is no potion also gets a bonus of its worth.
int item::createNamedRandom(description *out, int maxValue, int kind, int level)
{
    int others = 0;
    int bossDrop = 0;
    int n = 0;
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].charClass == 4)
            n++;
    }
    float share = (float)n / (float)nmPlayers;
    if (kind == 1)
        bossDrop = (int)((unsigned)syncRand() % 65535) > (int)(share * 65536.0f);
    for (int i = 0; namedItemTable[i].name; i++) {
        if (namedItemTable[i].flags2 & 0x10000)
            continue;
        if (kind != -1 && namedItemTable[i].category != kind)
            continue;
        if (namedItemTable[i].level > level)
            continue;
        if (namedItemTable[i].flags2 & (0x8000LL << 20))
            continue;
        if (bossDrop && namedItemTable[i].category == 1 && (namedItemTable[i].flags2 & 0x80000))
            continue;
        others++;
    }
    if (!others)
        return 0;
    int best = -1;
    for (int k = 0; k < 10; k++) {
        description d;
        int pick = syncRand() % others;
        for (int i = 0;; i++) {
            if (namedItemTable[i].flags2 & 0x10000)
                continue;
            if (kind != -1 && namedItemTable[i].category != kind)
                continue;
            if (namedItemTable[i].level > level)
                continue;
            if (namedItemTable[i].flags2 & (0x8000LL << 20))
                continue;
            if (bossDrop && namedItemTable[i].category == 1 && (namedItemTable[i].flags2 & 0x80000))
                continue;
            pick--;
            if (pick > 0)
                continue;
            char name[256];
            strcpy(name, namedItemTable[i].name);
            create(name, &d, -1, 1);
            int value = getValue(&d);
            if (!strstr(namedItemTable[i].name, "potion")) {
                int bonus = value - 1200;
                if (bonus < 0)
                    bonus = 0;
                bonus /= 2000;
                bonus = (int)powf(bonus, 0.66f) * 2;
                bonus++;
                if (bonus > 50)
                    bonus = 50;
                setAttribute(&d, 14, bonus, 0, 0);
            }
            if (value >= best && value <= maxValue) {
                *out = d;
                best = value;
            }
            break;
        }
    }
    if (best < 0)
        return 0;
    int extra = (out->entry->flags2 >> 11) & 0x1F;
    if (extra > 0)
        extra = syncRand() % extra;
    out->flags = (out->flags & ~0xF800) | (extra << 11);
    return 1;
}
