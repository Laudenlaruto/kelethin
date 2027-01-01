// item::getValue and item::createRandom (main/item): createRandom must stand behind getValue in one file, as in retail. When the compiler has seen
// getValue it fills the slots of two branches that lead to its call (0x00104E58, 0x00105164) with the reload of a register.
#include "gameobject.h"
#include "creature.h"
#include "net.h"
#include "attribute.h"

extern "C" float powf(float, float);
extern "C" char *strstr(const char *, const char *);

// `v` and a part of it more.
inline float raise(float v, float part) { return part * v + v; }

// The `k`th value of the attribute `type` of an item, 0 when it has none.
inline int damageAttribute(item::description *d, int type, int k = 0)
{
    for (int i = 0; i < 4; i++)
        if (d->attributes[i].type == type)
            return (&d->attributes[i].value)[k];
    return 0;
}

// What an attribute adds: a power of it, and `flat` when there is any.
#define ADD_WORTH(type, power, flat) value += powf(getAttribute(d, type), power) + (getAttribute(d, type) ? flat : 0.0f);

int item::getValue(description *d)
{
    static float typeScaleTab[7] = {1.1f, 0.85f, 0.85f, 1.1f, 1.0f, 1.0f, 1.0f};
    float base;
    float value;
    int lo, hi, i, j;

    if (d->entry->price > 0)
        return d->quantity * d->entry->price;
    base = 0.0f;

    if (d->entry->category == 0 && d->entry->weaponKind != 5) {
        float mn, mx;

        getDamageRangeAll(d, &lo, &hi, 0);
        mn = lo;
        mx = hi;
        mn *= 0.465994f;
        mx *= 0.465994f;
        for (i = 0; i < 4; i++) {
            switch (d->attributes[i].type) {
            case 0x1D:
                mn += damageAttribute(d, 0x1D) * 0.01f * 2.0f * mn * 0.459002f;
                mx += damageAttribute(d, 0x1D, 1) * 0.01f * 2.0f * mx * 0.459002f;
                break;
            case 0x15:
                mn += damageAttribute(d, 0x15) * 0.455006f;
                mx += damageAttribute(d, 0x15, 1) * 0.455006f;
                break;
            case 0x16:
                mn += damageAttribute(d, 0x16) * 0.457002f;
                mx += damageAttribute(d, 0x16, 1) * 0.457002f;
                break;
            case 0x17:
                mn += damageAttribute(d, 0x17) * 0.444f;
                mx += damageAttribute(d, 0x17, 1) * 0.444f;
                break;
            case 0x26:
                mn += damageAttribute(d, 0x26) * 0.453001f;
                mx += damageAttribute(d, 0x26, 1) * 0.453001f;
                break;
            case 0x18:
                mn += damageAttribute(d, 0x18) * 0.452f;
                mx += damageAttribute(d, 0x18, 1) * 0.452f;
                break;
            case 0x19:
                mn += damageAttribute(d, 0x19) * 0.22f;
                mx += damageAttribute(d, 0x19, 1) * 0.22f;
                break;
            case 0x1B:
                mn += damageAttribute(d, 0x1B) * 0.01f * mn * 1.271993f;
                mx += damageAttribute(d, 0x1B, 1) * 0.01f * mx * 1.271993f;
                break;
            case 0x1F: {
                float t = damageAttribute(d, 0x1F) * 0.01f;
                mn += damageAttribute(d, 0x1F, 1) * t * 0.938997f;
                mx += damageAttribute(d, 0x1F, 2) * t * 0.938997f;
                break;
            }
            case 0x20: {
                float t = damageAttribute(d, 0x20) * 0.01f;
                mn += damageAttribute(d, 0x20, 1) * t * 0.953996f;
                mx += damageAttribute(d, 0x20, 2) * t * 0.953996f;
                break;
            }
            case 0x21: {
                float t = damageAttribute(d, 0x21) * 0.01f;
                mn += damageAttribute(d, 0x21, 1) * t * 145.0816f;
                mx += damageAttribute(d, 0x21, 1) * t * 145.0816f;
                break;
            }
            case 0x22: {
                float t = damageAttribute(d, 0x22) * 0.01f;
                mn += damageAttribute(d, 0x22, 1) * t * 1.018995f;
                mx += damageAttribute(d, 0x22, 2) * t * 1.018995f;
                break;
            }
            case 0x14:
                mn = raise(mn, getAttribute(d, 0x14) * 0.09f);
                mx = raise(mx, getAttribute(d, 0x14) * 0.09f);
                break;
            }
        }
        float t = typeScaleTab[d->entry->weaponKind];
        mn *= t;
        mx *= t;
        base = (mn + mx) * 0.5f - (mx - mn) * 0.1f;
    }
    if (d->entry->category == 1) {
        base = getArmorBonus(d) * 0.6f;
    } else if (d->entry->category == 2) {
        base = 5.0f;
    }

    value = powf(base, 1.95f);
    for (j = 0; j < 4; j++) {
        switch (d->attributes[j].type) {
        case 0:
            ADD_WORTH(0, 1.853973f, 0.0f)
            break;
        case 1:
            ADD_WORTH(1, 1.874942f, 0.0f)
            break;
        case 2:
            ADD_WORTH(2, 1.670979f, 0.0f)
            break;
        case 3:
            ADD_WORTH(3, 1.506976f, 0.0f)
            break;
        case 4:
            ADD_WORTH(4, 1.781993f, 0.0f)
            break;
        case 5:
            ADD_WORTH(5, 1.391993f, 66.0f)
            break;
        case 6:
            ADD_WORTH(6, 1.392998f, 66.0f)
            break;
        case 7:
            ADD_WORTH(7, 1.887978f, 66.0f)
            break;
        case 8:
            ADD_WORTH(8, 1.889985f, 66.0f)
            break;
        case 9:
            ADD_WORTH(9, 1.94099f, 66.0f)
            break;
        case 10:
            ADD_WORTH(10, 1.919994f, 66.0f)
            break;
        case 11:
            ADD_WORTH(11, 1.72899f, 53.0f)
            break;
        case 12:
            ADD_WORTH(12, 1.699988f, 53.0f)
            break;
        case 13:
            if (d->entry->category != 1) {
                ADD_WORTH(13, 0.753997f, 0.0f)
                break;
            }
            // on armor it counts as 26
        case 26:
            ADD_WORTH(26, 1.996988f, 48.0f)
            break;
        case 28:
            ADD_WORTH(28, 2.151992f, 67.0f)
            break;
        case 30:
            ADD_WORTH(30, 1.982983f, 80.0f)
            break;
        case 37:
            value = raise(value, getAttribute(d, 37) * 0.01f);
            break;
        }
    }
    value *= 40.0f;
    if (strstr(d->entry->name, "spear"))
        value *= 0.005f;
    return (int)(value + 0.5f) * d->quantity;
}

extern "C" char *strcpy(char *, const char *);
extern "C" char *strcat(char *, const char *);

// What a weapon is for the odds: 0 magic staff, 1 one handed bow, 2 the rest; -1 for what is no weapon.
inline int weaponClass(item::itemTableEntry *e)
{
    if (e->category != 0)
        return -1;
    if (e->weaponKind == 6)
        return 0;
    if (e->weaponKind == 3 && (e->flags & 8))
        return 1;
    return 2;
}

// Where a piece of armor is worn, for the odds; -1 for what is no armor.
inline int armorClass(item::itemTableEntry *e)
{
    if (e->category != 1)
        return -1;
    if (e->armorKind == 11)
        return 0;
    if (e->armorKind == 4)
        return 1;
    if (e->armorKind == 9)
        return 2;
    if (e->armorKind == 12)
        return 3;
    return e->armorKind == 3 ? 4 : 5;
}

// Gives an item that is worth more than 1200 a bonus on what is found (at most 50).
inline void addValueBonus(item::description *d, int value)
{
    int bonus = value - 1200;
    if (bonus < 0)
        bonus = 0;
    bonus /= 2000;
    bonus = (int)powf(bonus, 0.66f) * 2;
    bonus++;
    if (bonus > 50)
        bonus = 50;
    setAttribute(d, 14, bonus, 0, 0);
}

// Makes what drops: the best of ten tries (fifteen for weapons) that is worth no more than `maxValue`. `kind` is the category (-1 any), `suffixMode` whether
// it gets a suffix (-1 by chance). All prefixes that the level allows are tried but on the first item.
int item::createRandom(description *out, int maxValue, int kind, int suffixMode, int level)
{
    int count = 0;
    int noHeavy = 0, onlyHeavy = 0;
    int weapon, armor;
    int prefixCount, suffixCount, tries, best;

    int n = 0;
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].charClass == 4)
            n++;
    }
    float share = (float)n / (float)nmPlayers;
    if (kind == 1) {
        if ((int)(share * 65536.0f) < (int)(syncRand() % 65535u))
            noHeavy = 1;
        else if (share > 0.0f)
            if (!(syncRand() % 65535u > 0xBFFF))
                onlyHeavy = 1;
    }
    weapon = -1;
    armor = -1;
    if (kind == 0) {
        float f = syncRand() * 0.0000152587890625f;
        if (f < 0.05f)
            weapon = 0;
        else if (f < 0.1f)
            weapon = 1;
        else
            weapon = 2;
    } else if (kind == 1) {
        float f = syncRand() * 0.0000152587890625f;
        if (f < 0.16f)
            armor = 0;
        else if (f < 0.32f)
            armor = 1;
        else if (f < 0.48f)
            armor = 2;
        else if (f < 0.64f)
            armor = 3;
        else if (f < 0.8f)
            armor = 4;
        else
            armor = 5;
    }
    for (int i = 0; itemTable[i].name; i++) {
        if (itemTable[i].flags2 & 0x10000)
            continue;
        if (kind != -1 && itemTable[i].category != kind)
            continue;
        if (itemTable[i].level > level)
            continue;
        if (itemTable[i].flags2 & 0x800000000LL)
            continue;
        if (onlyHeavy && itemTable[i].category == 1 && !(itemTable[i].flags2 & 0x80000) && !strstr(itemTable[i].name, "circlet"))
            continue;
        if (noHeavy && itemTable[i].category == 1 && (itemTable[i].flags2 & 0x80000))
            continue;
        if (itemTable[i].category == 0 && weaponClass(&itemTable[i]) != weapon)
            continue;
        if (itemTable[i].category == 1 && armorClass(&itemTable[i]) != armor)
            continue;
        count++;
    }
    if (count == 0)
        return 0;

    if (suffixMode == -1) {
        if (kind == 2)
            suffixMode = 1;
        else if (syncRand() % 65536 < 6500)
            suffixMode = 1;
    }
    prefixCount = 0;
    for (int i = 0; prefixTable[i].name; i++) {
        if (prefixTable[i].level <= level)
            prefixCount++;
    }
    suffixCount = 0;
    for (int i = 0; suffixTable[i].name; i++)
        suffixCount++;

    tries = 10;
    if (kind == 0)
        tries = 15;
    best = -1;
    for (int t = 0; t < tries; t++) {
        description d;
        int pick = syncRand() % count;
        for (int i = 0;; i++) {
            if (itemTable[i].flags2 & 0x10000)
                continue;
            if (kind != -1 && itemTable[i].category != kind)
                continue;
            if (itemTable[i].level > level)
                continue;
            if (itemTable[i].flags2 & 0x800000000LL)
                continue;
            if (onlyHeavy && itemTable[i].category == 1 && !(itemTable[i].flags2 & 0x80000) && !strstr(itemTable[i].name, "circlet"))
                continue;
            if (itemTable[i].category == 0 && weaponClass(&itemTable[i]) != weapon)
                continue;
            if (itemTable[i].category == 1 && armorClass(&itemTable[i]) != armor)
                continue;
            if (noHeavy && itemTable[i].category == 1 && (itemTable[i].flags2 & 0x80000))
                continue;
            pick--;
            if (pick >= 0)
                continue;

            int suffix = syncRand() % suffixCount;
            while (suffixTable[suffix].level > level)
                suffix = syncRand() % suffixCount;
            if (kind == 2) {
                char name[256];
                strcpy(name, itemTable[i].name);
                if (suffixMode > 0 && suffixTable[suffix].fileSuffix[itemTable[i].category] && !strstr(itemTable[i].name, "potion"))
                    strcat(name, suffixTable[suffix].fileSuffix[itemTable[i].category]);
                else
                    strcat(name, suffixTable[0].fileSuffix[itemTable[i].category]);
                create(name, &d, -1, 0);
                d.prefix = -1;
                if (suffixMode > 0 && suffixTable[suffix].fileSuffix[itemTable[i].category] && !strstr(itemTable[i].name, "potion"))
                    d.suffix = suffix;
                else
                    d.suffix = 0;
                int value = getValue(&d);
                if (!strstr(itemTable[i].name, "potion"))
                    addValueBonus(&d, value);
                if (value >= best && value <= maxValue) {
                    *out = d;
                    best = value;
                }
            } else {
                for (int p = 0; p < prefixCount; p++) {
                    if (prefixTable[p].level > level)
                        continue;
                    char name[256];
                    strcpy(name, itemTable[i].name);
                    if (t) {
                        if ((itemTable[i].flags2 & prefixTable[p].itemMask) || !prefixTable[p].itemMask) {
                            if (prefixTable[p].fileSuffix[itemTable[i].category])
                                strcat(name, prefixTable[p].fileSuffix[itemTable[i].category]);
                        }
                        if (suffixMode > 0 && suffixTable[suffix].fileSuffix[itemTable[i].category] && !strstr(itemTable[i].name, "potion"))
                            strcat(name, suffixTable[suffix].fileSuffix[itemTable[i].category]);
                    }
                    create(name, &d, -1, 0);
                    if (t) {
                        if ((itemTable[i].flags2 & prefixTable[p].itemMask) || !prefixTable[p].itemMask) {
                            if (prefixTable[p].fileSuffix[itemTable[i].category])
                                d.prefix = p;
                        }
                        if (prefixTable[p].flagMask) {
                            if (itemTable[i].flags & prefixTable[p].flagMask)
                                d.prefix = p;
                            else
                                d.prefix = -1;
                        }
                        if (suffixMode > 0 && suffixTable[suffix].fileSuffix[itemTable[i].category] && !strstr(itemTable[i].name, "potion"))
                            d.suffix = suffix;
                    }
                    int value = getValue(&d);
                    if (!strstr(itemTable[i].name, "potion"))
                        addValueBonus(&d, value);
                    if (value >= best && value <= maxValue) {
                        *out = d;
                        best = value;
                    }
                }
            }
            break;
        }
    }
    if (best < 0)
        return 0;
    int mesh = (out->entry->flags2 >> 11) & 0x1F;
    if (mesh > 0)
        mesh = syncRand() % mesh;
    out->flags = (out->flags & ~0xF800) | (mesh << 11);
    return 1;
}
