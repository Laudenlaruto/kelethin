#include "../ptrint.h"
#include "item.h"
#include "prop.h"
#include "gameobject.h"     // Gold
#include "net.h"
#include "vec.h"

// Picture `name` (e.g. "pic_sword3.tex"): group "pic_sword", entry id 3.
item::pic *item::picFind(char *name)
{
    char group[80];
    char *p;
    int id, n, i, j;

    strcpy(group, name);
    if (strrchr(group, '.'))
        *strrchr(group, '.') = 0;
    if (!group[0])
        return 0;
    p = group + strlen(group) - 1;
    while (p > group && *p >= '0' && *p <= '9')
        p--;
    p++;
    id = -1;
    n = atoi(p);
    if (*p)
        id = n;
    *p = 0;
    for (i = 0; i < nmPicGroups; i++) {
        if (strcmp(group, picGroup[i].name) == 0) {
            for (j = 0; j < picGroup[i].count; j++)
                if (picGroup[i].pics[j].id == id)
                    return &picGroup[i].pics[j];
        }
    }
    return 0;
}

void item::picInit()
{
    int size;
    int i;

    cdDirectoryLookup("piccache.hdr", 0, &size, 0);
    size = sectorAlign(size);
    picLumpHeader = (int *)memAlloc(size, "picCache header");
    cdLoad("piccache.hdr", picLumpHeader, size, 0);
    nmPicGroups = *picLumpHeader;
    picGroup = (picGroupInfo *)(picLumpHeader + 1);
    for (i = 0; i < nmPicGroups; i++) {
#ifdef FAYDARK_PC
        FILE_RELOCATE(picGroup[i].name, picLumpHeader);
        FILE_RELOCATE(picGroup[i].pics, picLumpHeader);
#else
        picGroup[i].name += (ptrint)picLumpHeader;
        picGroup[i].pics = (pic *)((char *)picGroup[i].pics + (ptrint)picLumpHeader);
#endif
    }
}

int item::picKickOneOut()
{
    int oldest = drawFrameNm - 8;
    int victim = -1;
    int i, j;

    for (i = 0; i < 64; i++) {
        if (i != picInProgress && picList[i].name[0] && picList[i].lastUsed < oldest) {
            oldest = picList[i].lastUsed;
            victim = i;
        }
    }
    if (victim >= 0) {
        picList[victim].name[0] = 0;
        for (j = 0; picList[victim].blocks[j] >= 0; j++)
            picBuffer[picList[victim].blocks[j]][0] = 0;
        return 1;
    }
    return 0;
}

void item::picAdd(char *name)
{
    int i;

    for (;;) {
        for (i = 0; i < 64 && picList[i].name[0]; i++)
            ;
        if (i != 64)
            break;
        if (!picKickOneOut())
            return;
    }
    strcpy(picList[i].name, name);
    picList[i].blocks[0] = -1;
    picList[i].lastUsed = drawFrameNm;
    picsToLoad = 1;
}

int item::getArmorBonus(description *d)
{
    int armor = d->entry->armor;
    if (getAttribute(d, 13))
        armor += (int)(armor * (getAttribute(d, 13) * 0.01f));
    return armor;
}

int item::getAttackBonus(description *d)
{
    float attack = d->entry->attack;
    if (getAttribute(d, 35)) {
        // the sum goes through its own variable: that is what puts the product first in the add
        float sum = getAttribute(d, 35) * 0.01f * attack + attack;
        attack = sum;
    }
    return (int)attack;
}

void item::getnthPipeString(const unsigned short *s, int n, unsigned short *out)
{
    while (n) {
        if (*s == '|')
            n--;
        s++;
    }
    while (*s && *s != '|')
        *out++ = *s++;
    *out = 0;
}

float item::getWeight(description *d)
{
    float weight = d->entry->weight;
    if (weight > 15.0f)
        weight -= (weight - 15.0f) * 0.7692308f;
    weight *= d->quantity;
    return getAttribute(d, 36) * 0.01f * weight + weight;
}

void item::getDamageRange(description *d, int *lo, int *hi)
{
    int min = d->entry->damageMin;
    int max = d->entry->damageMax;
    int bonus = getAttackBonus(d);
    int low, high;
    min += bonus;
    max += bonus;
    low = (int)(min * getDamageMultiplier(d) + 0.5f);
    high = (int)(max * getDamageMultiplier(d) + 0.5f);
    *lo = low;
    *hi = high;
}

float item::getDamageMultiplier(description *d)
{
    return 1.0f;
}

int item::getEnchantmentValue(description *d)
{
    return (d->flags & (1LL << 33)) ? 7 : 0;
}

int item::getWeaponType(itemTableEntry *e)
{
    if (e->category != 0)
        return -1;
    if (e->weaponKind == 6)
        return 0;
    if (e->weaponKind == 3 && (e->flags & 8))
        return 1;
    return 2;
}

int item::getArmorType(itemTableEntry *e)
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

// A glowing halo for enchanted items, brighter with the level; none below level 1.
void item::setupHalo(description *d, float size)
{
    static HaloDef halos[2] = {{{10, 10, 68, 64}, 200.0f}, {{60, 60, 68, 72}, 100.0f}};
    short level = enchantLevel(d);
    float glow;

    if (level <= 0) {
        modelSetHalo(halos, 0);
        return;
    }
    glow = level * 0.025f + 0.6f;
    if (glow > 1.0f)
        glow = 1.0f;
    halos[0].size = size * 200.0f;
    halos[1].size = size * 100.0f;
    halos[0].color[3] = (int)(glow * 64.0f);
    halos[1].color[3] = (int)(glow * 72.0f);
    modelSetHalo(halos, 2);
}

#ifdef FAYDARK_PC
const int NAMED = 733, OLD_NAMED = 0x45D17180;
#endif
void item::pack(description *d)
{
#ifdef FAYDARK_PC
    // Named items have negative numbers, as on the PS2, where their table ends in front of the other one
    itemTableEntry *e = d->entry;
    d->entry.at = e >= namedItemTable && e < namedItemTable + NAMED ? int(e - namedItemTable) - NAMED : int(e - itemTable);
#else
    d->entry = (itemTableEntry *)(d->entry - itemTable);
#endif
}

void item::unpack(description *d)
{
#ifdef FAYDARK_PC
    int n = d->entry.at;
    if (unsigned(n - OLD_NAMED) < unsigned(NAMED))      // from before they had those numbers
        n -= OLD_NAMED + NAMED;
    d->entry = n >= -NAMED && n < 0 ? &namedItemTable[n + NAMED] : &itemTable[n];
#else
    d->entry = &itemTable[FILE_OFFSET(d->entry)];
#endif
}

void item::getPicSize(int size, description *d, int *width, int *height)
{
    char name[64];
    pic *p;

    getPicName(name, size, d);
    p = picFind(name);
    if (!p) {
        *width = 0;
        *height = 0;
    } else {
        *width = p->width;
        *height = p->height;
    }
}

void *item::getPic(int size, description *d)
{
    char name[64];
    void *tex;

    getPicName(name, size, d);
    tex = picGet(name);
    if (!tex)
        tex = lumpFindResource("equipmnt.lmp", "pic_dagger1.tex");
    return tex;
}


// item::makeRandomPotion is in isolated.cpp.

// Adds a random item to `l` that isn't in it yet (gives up after two tries).
void item::createUniqueRandom(list *l, int level, int unused, int c)
{
    description d;
    int tries = 0;
    int unique, i, n;

    do {
        tries++;
        unique = 1;
        if (tries >= 3)
            return;
        createRandom(&d, level, c, -1, 1);
        n = l->used;
        for (i = 0; i < n; i++) {
            if (l->slots[i].entry && d.entry == l->slots[i].entry && d.flags == l->slots[i].flags)
                unique = 0;
        }
    } while (!unique);
    l->slots[n].entry = d.entry;
    l->slots[n].quantity = d.quantity;
    l->used = n + 1;
    l->slots[n].flags = d.flags;
}

// Cuts a gender suffix ("_m", "_f", "_n", "_p"; German "_ms", "_fs", "_mp",
// "_fp") off the end of `s` and returns which it was (1-4; 0 if unrecognised,
// -1 if there is none).
int item::findAndStripGender(unsigned short *s)
{
    int n = ustrlen(s);
    unsigned short c;

    if (language == 4) {
        if (s[n - 2] != '_')
            return 0;
        c = s[n - 1];
        if (c == 'm' || c == 'M') {
            s[n - 2] = 0;
            return 1;
        }
        if (c == 'f' || c == 'F') {
            s[n - 2] = 0;
            return 2;
        }
        if (c == 'n' || c == 'N') {
            s[n - 2] = 0;
            return 3;
        }
        if (c == 'p' || c == 'P') {
            s[n - 2] = 0;
            return 4;
        }
        s[n - 2] = 0;
        return 0;
    }
    if (language == 3) {
        if (s[n - 3] != '_')
            return -1;
        if ((s[n - 2] == 'm' || s[n - 2] == 'M') && (s[n - 1] == 's' || s[n - 1] == 'S')) {
            s[n - 3] = 0;
            return 1;
        }
        if ((s[n - 2] == 'f' || s[n - 2] == 'F') && (s[n - 1] == 's' || s[n - 1] == 'S')) {
            s[n - 3] = 0;
            return 2;
        }
        if ((s[n - 2] == 'm' || s[n - 2] == 'M') && (s[n - 1] == 'p' || s[n - 1] == 'P')) {
            s[n - 3] = 0;
            return 3;
        }
        if ((s[n - 2] == 'f' || s[n - 2] == 'F') && (s[n - 1] == 'p' || s[n - 1] == 'P')) {
            s[n - 3] = 0;
            return 4;
        }
        s[n - 3] = 0;
        return 0;
    }
    return 0;
}

void item::init()
{
    int i;

    for (i = 0; globalItem[i].name0; i++) {
        globalItem[i].resource0 = lumpFindResource("equipmnt.lmp", globalItem[i].name0);
        globalItem[i].resource1 = lumpFindResource("equipmnt.lmp", globalItem[i].name1);
    }
    for (i = 0; itemTable[i].name; i++) {
        description d;
        create(itemTable[i].name, &d, -1, 0);
        d.quantity = 1;
        if (itemTable[i].weaponKind == 4)
            itemTable[i].shotAnim = lumpFindResource("equipmnt.lmp", "compbow_shot.anm");
    }
}

void item::createNamedList()
{
    int i;

    for (i = 0; namedItemTable[i].name; i++) {
        description d;
        char name[256];
        strcpy(name, namedItemTable[i].name);
        create(name, &d, -1, 1);
        getValue(&d);
    }
}

int item::getProxyMeshId(description *d)
{
    int id;
    if (d->flags & (1LL << 36))
        id = d->entry->proxyMeshId + (int)((d->flags >> 11) & 0x1F);
    else
        id = d->entry->proxyMeshId;
    return id;
}

static inline long long seedOf(item::description *d)
{
    return *(unsigned int *)&d->prefix;     // prefix, suffix and the halfword after them
}

// The seed is compared as a zero-extended 64-bit value (lwu).
bool item::description::compareToItem(description *other)
{
    if (other->entry && flags == other->flags && entry == other->entry
        && seedOf(this) == seedOf(other))
        return true;
    return false;
}
