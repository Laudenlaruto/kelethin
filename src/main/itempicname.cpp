// item::getPicName (main/item), on its own.
#include "gameobject.h"
#include "creature.h"

// The name of an item's picture for the race `size`: the last digits tell its magic; the circlets of cloth are pictures of helmets for some races.
void item::getPicName(char *out, int size, description *d)
{
    static char *raceArmorPrefix[10] = {
        "bm", "bf", "wem", "wef", "hem",
        "hef", "em", "ef", "dem", "def"};
    char name[256];
    if (d->entry->texture)
        sprintf(name, "%s.tex", d->entry->texture);
    else
        strcpy(name, globalItem[d->entry->proxyMeshId].name1);
    sprintf(out, "%s", name);
    if (d->entry->category == 0 && !(d->flags & (1LL << 34))) {
        int prefix = d->prefix;
        int look = 1;
        if (prefix != 0xFF)
            look = prefixTable[prefix].picVariantA;
        if (d->entry->weaponKind == 4)
            look = 1;
        if (prefix != 0xFF && (d->flags & 0x800000))
            look = prefixTable[prefix].picVariantC;
        if (strstr(d->entry->name, "+"))
            look = (d->entry->damageMin + d->entry->damageMax) % 18;
        if (look == 0)
            look = 1;
        if (d->entry->texture)
            sprintf(name, "%s.tex", d->entry->texture);
        else
            strcpy(name, globalItem[d->entry->proxyMeshId].name1);
        sprintf(out, "%s", name);
        int kind = ((d->flags >> 11) + 1) & 0x1F;
        sprintf(out + strlen(out) - 5, "%d%d.tex", kind, look);
    } else if (d->entry->category == 1) {
        if (d->entry->armorKind == 3)
            return;
        int small = size == 6 || size == 7;
        bool odd = size % 2;
        if (!strstr(d->entry->name, "circlet")) {
            if (d->flags & 0x80000) {
                if (!odd && !small)
                    size = 6;
                else if (odd == 1 && !small)
                    size = 7;
            } else {
                if (!odd && small)
                    size = 0;
                else if (odd == 1 && small)
                    size = 1;
            }
        }
        if (strstr(d->entry->name, "circlet") && (size == 6 || size == 7)) {
            int n;
            if (strstr(d->entry->name, "circlet1")) {
                sscanf(d->entry->name, "circlet1%d", &n);
                sprintf(name, "cloth1helmet6%d.tex", n);
            } else if (strstr(d->entry->name, "circlet2")) {
                sscanf(d->entry->name, "circlet2%d", &n);
                sprintf(name, "cloth2helmet6%d.tex", n);
            } else {
                sscanf(d->entry->name, "circlet3%d", &n);
                sprintf(name, "cloth3helmet6%d.tex", n);
            }
        }
        sprintf(out, "%s_%s", raceArmorPrefix[size], name);
        int prefix = d->prefix;
        int look = prefixTable[prefix].picVariantB;
        if (strstr(d->entry->name, "+"))
            look = getValue(d) % 4;
        if (prefix == 0xFF)
            look = 1;
        sprintf(out + strlen(out) - 4, "%d.tex", look);
    } else {
        if (strstr(out, "1.tex")) {
            sprintf(out + strlen(out) - 5, "%d.tex", (int)(((d->flags >> 11) + 1) & 0x1F));
        }
    }
}
