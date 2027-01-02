// The character editor (character.h), on the game's side
#include "../../src/main/gameobject.h"
#include "../../src/main/net.h"
#include "../../src/main/inventory.h"
#include "../../src/main/player.h"
#include "../../src/main/skillbase.h"
#include "character.h"

extern "C" int snprintf(char *, __SIZE_TYPE__, const char *, ...);
extern "C" char *strncpy(char *, const char *, __SIZE_TYPE__);
extern int experienceTable[];
extern int nmPlayers, gamePause, frontEndRunning, coreLoading;
extern char netNetworkMode, cutMode;
int DLG_Active();
int inventoryCheckWieldingStatus(int p, item::description *d);
void equipItem(int p, item::description *d, int silent);
void unequipItem(int p, item::description *d);
int addItemToInventory(int p, item::description *d, int hint);
void givePlayerSkill(int skill, int p);
void givePlayerFeat(long long feat, int p, int slot);
int playerGetSkillRank(int p, int skill);
void playerSetSkillRank(int p, int skill, int rank);
void playerRecomputeAbilityModifiers();
void playerRecomputeWeight(int p);
void updateRamSlot(int pad, int one);
extern char ramSlot[0xB29C8];
int playerGetPotionsLeft(int p, int energy);
void inventorySwitchDualWield(int p, item::description *d);
void resetPlayerAnimations(int p);
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void engineRemoveTask(void (*task)());

namespace {
int who = 0;                                    // the player who is changed
const char *said = "";                          // why the last change did not happen, on the page and in the row of saidOf
int saidOf = -1;
const int MOST_LEVEL = 50, MOST_RANK = 20, MOST_POINTS = 200;     // (a byte holds the attribute points, and every level earned adds to them)

int within(int v, int by, int low, int high) { return v + by < low ? low : v + by > high ? high : v + by; }
bool can(int p)
{
    return p < nmPlayers && player[p].creature && player[p].hp > 0 && netPlayerIsLocal(p);
}
// Not while the game shows a menu of its own, which has its own view of the character
bool ready() { return gameIsFree() && can(who); }      // (nobody else when he dies: a key may still be held)
}

bool gameIsFree() { return !(netNetworkMode || frontEndRunning || coreLoading || gamePause || interfaceOn || cutMode || DLG_Active()); }

void gameText(char *to, int room, const unsigned short *from)
{
    int n = 0;
    for (; *from && n < room - 4; from++) {
        const unsigned c = *from;
        if (c < 0x80)
            to[n++] = c < 32 ? ' ' : c;
        else if (c < 0x800)
            to[n++] = 0xC0 | c >> 6, to[n++] = 0x80 | (c & 63);
        else
            to[n++] = 0xE0 | c >> 12, to[n++] = 0x80 | (c >> 6 & 63), to[n++] = 0x80 | (c & 63);
    }
    to[n] = 0;
}

namespace {
// ---------------------------------------------------------------- level
int pointsFor(int level) { return level < 6 ? 1 : level < 16 ? 2 : level < 26 ? 3 : level < 36 ? 4 : 5; }      // givePlayerExperience()
void setLevel(PlayerGold *g, int level)
{
    if (level == g->level)                      // at either end: the experience stays
        return;
    for (; g->level < level; g->level++)
        g->skillPoints += pointsFor(g->level), g->abilityPoints = within(g->abilityPoints, 3, 0, MOST_POINTS);
    for (; g->level > level; g->level--) {
        g->skillPoints -= pointsFor(g->level - 1), g->abilityPoints = within(g->abilityPoints, -3, 0, MOST_POINTS);
        if (g->skillPoints < 0)
            g->skillPoints = 0;
    }
    g->takenLevel = level, g->experience = experienceTable[level - 1];
}

const int TWO_WEAPONS = 0x40000;                // a feat
// ---------------------------------------------------------------- skills: those of the class's tree (statsRunSkillTree() has the same lists, as its own)
struct Entry { short skill; int feat, level; };     // skill -1: a feat
const Entry trees[5][18] = {
    {{60, 0, 1}, {61, 0, 1}, {-1, 0x20000, 3}, {-1, 16, 3}, {2, 0, 5}, {-1, 64, 5}, {49, 0, 5}, {53, 0, 8}, {38, 0, 15}, {-1, 0x40000, 10}, {35, 0, 15}, {41, 0, 10}, {51, 0, 20}, {9, 0, 15}},
    {{60, 0, 1}, {16, 0, 1}, {-1, 64, 5}, {34, 0, 5}, {55, 0, 8}, {54, 0, 8}, {10, 0, 8}, {15, 0, 10}, {17, 0, 10}, {20, 0, 10}, {21, 0, 15}, {31, 0, 20}, {39, 0, 15}, {22, 0, 25}},
    {{60, 0, 1}, {61, 0, 1}, {4, 0, 3}, {-1, 16, 5}, {59, 0, 5}, {6, 0, 8}, {36, 0, 8}, {-1, 64, 10}, {5, 0, 10}, {9, 0, 15}, {11, 0, 15}, {49, 0, 15}, {40, 0, 20}, {42, 0, 25}},
    {{60, 0, 1}, {48, 0, 1}, {61, 0, 1}, {33, 0, 10}, {46, 0, 3}, {-1, 64, 8}, {44, 0, 5}, {43, 0, 10}, {19, 0, 15}, {32, 0, 12}, {45, 0, 15}, {47, 0, 20}, {50, 0, 20}, {-1, 0x40000, 20}},
    {{60, 0, 1}, {23, 0, 1}, {-1, 0x200, 3}, {37, 0, 5}, {58, 0, 8}, {-1, 64, 8}, {1, 0, 10}, {-1, 16, 10}, {14, 0, 15}, {57, 0, 15}, {12, 0, 12}, {8, 0, 18}, {7, 0, 20}, {56, 0, 25}, {52, 0, 23}, {13, 0, 20}, {18, 0, 28}},
};
int featNode(PlayerGold *g, int feat)
{
    for (int i = 0; i < 64; i++)
        if (gSkillTree[g->charClass].nodes[i].props.featId == feat)
            return i;
    return -1;
}
int rankOf(int p, const Entry &e) { return e.skill >= 0 ? playerGetSkillRank(p, e.skill) : playerGetFeatRank(p, e.feat); }
void freeSlots(PlayerGold *g, const Entry &e)
{
    for (int i = 0; i < 15; i++) {
        PlayerGold::SkillSlot &s = g->skillSlots[i];
        const bool isSkill = !strcmp(s.name, "newstyle");       // a slot that was used before keeps its old feat
        if (s.skill != -1 && isSkill == (e.skill >= 0) && (isSkill ? s.skill == e.skill : s.feat == e.feat))
            memset(&s, 0, sizeof s), s.skill = -1;
    }
}
void setRank(int p, const Entry &e, int rank)
{
    PlayerGold *g = &player[p];
    if (e.skill < 0) {
        const int node = featNode(g, e.feat);
        if (node < 0)
            return;
        if (rank && g->featRank[node] <= 0)
            givePlayerFeat(e.feat, p, -1);
        if (!rank)
            freeSlots(g, e), g->learnedFeats &= ~(long long)e.feat;
        if (!rank && e.feat == TWO_WEAPONS && g->weaponSets[2]) {       // two weapons: the second goes into the bag
            g->weaponSets[2] = 0, g->equipped[1] = 0;
            if (g->animSet == 7)
                g->animSet = 0, resetPlayerAnimations(p);
        }
        g->featRank[node] = rank;
    } else if (rank) {
        if (playerGetSkillRank(p, e.skill) <= 0)
            givePlayerSkill(e.skill, p);            // on the list of the quick spells
        playerSetSkillRank(p, e.skill, rank);
    } else {                                        // as if it had never been learned: the list has no gaps
        freeSlots(g, e);
        int to = 0;
        for (int i = 0; i < 64 && g->skills[i].id != -1; i++)
            if (g->skills[i].id != e.skill)
                g->skills[to++] = g->skills[i];
        for (; to < 64 && g->skills[to].id != -1; to++)
            g->skills[to].id = g->skills[to].rank = -1;
    }
}

// ---------------------------------------------------------------- equipment
enum { WEAPON, SECOND, BOW, RING2 = 11 };
struct Place { const char *name; int slot, kind; };     // where it is worn, and itemTableEntry::armorKind
const Place places[] = {{"Weapon", -1, 0}, {"Second weapon", -1, 0}, {"Bow or spear", -1, 2}, {"Shield", 3, 3}, {"Helmet", 11, 11}, {"Armor", 4, 4}, {"Gloves", 9, 9}, {"Leggings", 12, 12}, {"Boots", 10, 10},
                        {"Amulet", 7, 7}, {"Ring", 5, 5}, {"Second ring", 6, 5}, {"Earring", 14, 14}};
const int PLACES = sizeof places / sizeof *places;
item::itemTableEntry *fits[1300];               // what the player can use in the place where he looks, the weakest first; 0 is nothing at all
int fitting = 0, seen = -1, looksAt = -1, looksFor = -1;    // seen: the one that is shown, -1 what is worn

item::description *worn(PlayerGold *g, int place) { return place <= BOW ? g->weaponSets[place == WEAPON ? 0 : place == SECOND ? 2 : 1] : g->equipped[places[place].slot]; }
bool isNamed(item::itemTableEntry *e) { return e >= item::namedItemTable && e < item::namedItemTable + 733; }
bool belongs(item::itemTableEntry *e, int place)
{
    const bool shoots = e->weaponKind == 4 || (e->weaponKind == 6 && !strstr(e->name, "potion"));
    if (place == WEAPON)
        return e->category == 0 && (e->armorKind == 0 || e->armorKind == 2) && !shoots && e->weaponKind != 6;
    if (place == SECOND)
        return e->category == 0 && e->armorKind == 0 && !shoots;
    if (place == BOW)
        return e->category == 0 && shoots;
    return e->category != 0 && e->armorKind == places[place].kind;
}
void nameOf(item::description *d, char *to, int room) { gameText(to, room, item::getName(d, 1)); }
int lowestLevel(item::itemTableEntry *e)
{
    item::description d;
    item::create(e->name, &d, 0, isNamed(e));
    const int asks = getAttribute(&d, 14);
    return asks > e->level ? asks : e->level;
}
void look(int p, int place)
{
    static short level[1300];
    fitting = 1, fits[0] = 0, level[0] = -1, seen = -1, looksAt = place, looksFor = p;
    if (place == SECOND && playerGetFeatRank(p, TWO_WEAPONS) <= 0)
        return;
    for (int t = 0; t < 2; t++)
        for (item::itemTableEntry *e = t ? item::namedItemTable : item::itemTable; e->name && fitting < 1300; e++) {
            if (!belongs(e, place))
                continue;
            item::description d;
            item::create(e->name, &d, 0, t);
            if (inventoryCheckWieldingStatus(p, &d))
                continue;
            char name[128];
            nameOf(&d, name, sizeof name);
            if (!*name || name[2] == ':')       // no text: the makers' leftovers
                continue;
            const int l = lowestLevel(e);
            int at = fitting++;
            for (; level[at - 1] > l; at--)
                fits[at] = fits[at - 1], level[at] = level[at - 1];
            fits[at] = e, level[at] = l;
        }
}
// ---------------------------------------------------------------- magic powers: an item has room for four
enum { PLAIN, PERCENT, PAIR, BURST, CLOUD };    // what the three numbers are: one; one in percent; from, to; chance, from, to; chance, size
enum { ON_WEAPON = 1, ON_ARMOR = 2, ON_JEWEL = 4, ON_ALL = 7 };
struct Power { short type; const char *name; short low, high; char form, on; };
const Power allPowers[] = {
    {21, "fire damage", 1, 200, PAIR, ON_WEAPON}, {22, "cold damage", 1, 200, PAIR, ON_WEAPON}, {24, "shock damage", 1, 200, PAIR, ON_WEAPON}, {23, "poison damage", 1, 200, PAIR, ON_WEAPON},
    {38, "disease damage", 1, 200, PAIR, ON_WEAPON}, {25, "damage to insects", 1, 200, PAIR, ON_WEAPON}, {27, "damage to the undead", 1, 200, PERCENT, ON_WEAPON}, {35, "more damage", 1, 600, PERCENT, ON_WEAPON},
    {29, "critical hits", 1, 50, PERCENT, ON_WEAPON}, {28, "destroys the undead", 1, 50, PERCENT, ON_WEAPON}, {26, "destroys insects", 1, 50, PERCENT, ON_WEAPON},
    {20, "attack speed", 1, 4, PLAIN, ON_WEAPON},       // not more: the item's page in the game has a word for each
    {31, "fire burst", 1, 200, BURST, ON_WEAPON}, {32, "frost burst", 1, 200, BURST, ON_WEAPON}, {34, "lightning burst", 1, 200, BURST, ON_WEAPON}, {33, "poison cloud", 0, 3, CLOUD, ON_WEAPON},        // (nor here)
    {7, "strength", 1, 100, PLAIN, ON_ALL}, {8, "intelligence", 1, 100, PLAIN, ON_ALL}, {9, "dexterity", 1, 100, PLAIN, ON_ALL}, {10, "stamina", 1, 100, PLAIN, ON_ALL},
    {5, "health", 1, 300, PLAIN, ON_ALL}, {6, "mana", 1, 300, PLAIN, ON_ALL}, {11, "health comes back faster", 1, 300, PERCENT, ON_ALL}, {12, "mana comes back faster", 1, 300, PERCENT, ON_ALL},
    {13, "armor", 1, 200, PLAIN, ON_WEAPON | ON_JEWEL}, {13, "more armor", 1, 600, PERCENT, ON_ARMOR},
    {0, "resist fire", 1, 70, PERCENT, ON_ALL}, {1, "resist cold", 1, 70, PERCENT, ON_ALL}, {2, "resist poison", 1, 70, PERCENT, ON_ALL}, {3, "resist disease", 1, 70, PERCENT, ON_ALL},
    {4, "resist magic", 1, 70, PERCENT, ON_ALL}, {30, "resist stun", 1, 100, PERCENT, ON_ALL}, {36, "weight", -90, -1, PERCENT, ON_ALL}, {37, "price", 1, 100, PERCENT, ON_ALL},
};
const int POWERS = sizeof allPowers / sizeof *allPowers;
const Power *powerOf(item::description *d, int type)
{
    for (int i = 0; i < POWERS; i++)
        if (allPowers[i].type == type && allPowers[i].on & 1 << d->entry->category)
            return &allPowers[i];
    return 0;
}
void strengthOf(const Power *p, const item::attribute &a, char *to, int room)
{
    if (p->form == PAIR)
        snprintf(to, room, "%d to %d", a.value, a.v1);
    else if (p->form == BURST)
        snprintf(to, room, "%d to %d, in %d %% of the hits", a.v1, a.v2, a.value);
    else if (p->form == CLOUD)
        snprintf(to, room, "%d, in %d %% of the hits", a.v1, a.value);
    else
        snprintf(to, room, p->form == PERCENT ? "%d %%" : "%d", a.value);
}
void powers(item::description *d, char *to, int room)   // (what an item asks for, 14 to 19, 39 and 40, is not told: it decides what is listed at all)
{
    int n = 0;
    to[0] = 0;
    for (int i = 0; i < 4 && n < room - 80; i++)
        if (const Power *p = powerOf(d, d->attributes[i].type)) {
            n += snprintf(to + n, room - n, ", %s ", p->name);
            strengthOf(p, d->attributes[i], to + n, room - n), n += strlen(to + n);
        }
}
void describe(item::description *d, char *to, int room)
{
    char special[200];
    powers(d, special, sizeof special);
    int low = 0, high = 0;
    item::getDamageRange(d, &low, &high);
    if (d->entry->category == 0)
        snprintf(to, room, "Damage %d to %d%s.", low, high, special);
    else if (d->entry->category == 1)
        snprintf(to, room, "Armor %d%s.", item::getArmorBonus(d), special);
    else
        snprintf(to, room, "%s.", *special ? special + 2 : "Nothing special");
    if (*to >= 'a' && *to <= 'z')
        *to -= 32;
}
void putOn(int p, int place)
{
    PlayerGold *g = &player[p];
    if (place <= BOW && ((Player *)(Creature *)g->creature)->action != PLAYER_IDLE) {
        said = "Not in the middle of a blow.";
        return;
    }
    item::description *now = worn(g, place);
    if (!fits[seen]) {
        if (now && place != SECOND)
            unequipItem(p, now);
        else if (now)
            inventorySwitchDualWield(p, now), playerRecomputeAbilityModifiers();
        seen = -1;
        return;
    }
    item::description d;
    item::create(fits[seen]->name, &d, 0, isNamed(fits[seen]));
    if (inventoryCheckWieldingStatus(p, &d)) {  // he has changed since the list was made
        looksAt = -1;
        return;
    }
    if (g->carry.weight + item::getWeight(&d) >= g->carry.maxWeight) {
        said = "That is too heavy: more strength, or less in the bags.";
        return;
    }
    if (place == SECOND && (!g->weaponSets[0] || g->weaponSets[0]->entry->armorKind != 0)) {
        said = "That needs a weapon for one hand in the first place.";
        return;
    }
    const int at = addItemToInventory(p, &d, 0);
    if (at < 0) {
        said = "The bag is full. Sell or drop something first.";
        return;
    }
    playerRecomputeWeight(p);
    item::description *own = &g->pages[(int)d.entry->category].slots[at], *second = g->weaponSets[2];
    if (place <= SECOND)                        // the game puts a new one into the second hand when the first has one
        g->weaponSets[2] = 0, g->equipped[1] = 0;
    if (place == WEAPON)
        g->weaponSets[0] = 0, g->equipped[0] = 0;
    if (places[place].kind == 5)
        g->equipped[places[place].slot] = 0;
    equipItem(p, own, 1);
    if (place == WEAPON && second && d.entry->armorKind == 0)
        equipItem(p, second, 1);
    if (place == RING2 && g->equipped[5] == own)
        g->equipped[6] = own, g->equipped[5] = 0;
    seen = -1;
}

int magicOn = 0;                                // the place whose item is changed
void newPower(item::attribute &a, const Power *p, int strength)
{
    const bool burst = p->form >= BURST;
    a.type = p->type, a.value = burst ? 10 : strength, a.v1 = a.v2 = 0;
    if (burst)
        a.v1 = strength;
    if (p->form == PAIR || p->form == BURST)
        (burst ? a.v2 : a.v1) = strength + strength / 4 + 1;
}
void changePower(item::attribute &a, const Power *p, int by)
{
    const int now = p->form >= BURST ? a.v1 : a.value;
    if (by > 0 ? now >= p->high : now <= p->low)            // what the game gave may be beyond: it stays
        return;
    by = within(now, p->high >= 300 ? by * 5 : by, p->low, p->high > now ? p->high : now) - now;
    if (p->form < BURST)
        a.value += by;
    if (p->form == PAIR)
        a.v2 = 0;                               // no end, when it came from a spell
    if (p->form >= PAIR)
        a.v1 += by;
    if (p->form == BURST)
        a.v2 += by;
}
void nextWorn(PlayerGold *g, int by)
{
    for (int n = 0; n < PLACES; n++)
        if (magicOn = (magicOn + by + PLACES) % PLACES, worn(g, magicOn))
            break;
}
// More than 100 % in all would count as health, and the game does not expect that
bool resistsAll(PlayerGold *g, int type, int more) { return type < 5 && g->creature->resist[type] * 100 + more > 100.5f; }
void changeMagic(PlayerGold *g, int row, int by)
{
    item::description *d = worn(g, magicOn);
    if (!row || !d)
        return nextWorn(g, by);
    item::attribute &a = d->attributes[(row - 1) / 2];
    const Power *now = powerOf(d, a.type);
    if (row % 2 == 0) {
        if (now && by > 0 && resistsAll(g, now->type, 1))
            said = "All that you wear already resists 100 %.";
        else if (now)
            changePower(a, now, by);
        return;
    }
    // the next power that this kind of item can have and this one does not have yet; between the last and the first there is none at all
    int at = now ? int(now - allPowers) : by > 0 ? -1 : POWERS;
    for (bool free = false; !free;) {
        at += by;
        if (at < 0 || at >= POWERS) {
            a.type = -1, a.value = a.v1 = a.v2 = 0;
            return;
        }
        free = allPowers[at].on & 1 << d->entry->category && !resistsAll(g, allPowers[at].type, 1 + allPowers[at].high / 20);
        for (int i = 0; i < 4; i++)
            free = free && d->attributes[i].type != allPowers[at].type;
    }
    newPower(a, &allPowers[at], allPowers[at].low < 0 ? -10 : 1 + allPowers[at].high / 20);
}

// ---------------------------------------------------------------- potions
struct Potion { const char *name; int sizes; const char *sorts[9]; };
const Potion potions[] = {
    {"Healing", 9, {"leshealingpotion", "smallhealpotion", "minorhealpotion", "healingpotion", "largehealpotion", "greathealpotion", "exhealingpotion", "gianthealpotion", "fullhealpotion"}},
    {"Mana", 9, {"lesrejuvpotion", "smallrejuvpotion", "minorrejuvpotion", "rejuvpotion", "largerejuvpotion", "greatrejuvpotion", "exrejuvpotion", "giantrejuvpotion", "fullrejuvpotion"}},
    {"To throw", 3, {"firepotion", "gaspotion", "explodingpotion"}},
    {"To the town and back", 1, {"recallpotion"}},
};
const int POTIONS = sizeof potions / sizeof *potions, MOST_POTIONS = 99;
int sort[POTIONS];
// Gems stand in the table kind by kind, the worst quality first (of level 3) and the one with the plain name third
const int GEM = POTIONS * 2, QUALITY = GEM + 1, GEMS = GEM + 2, BAG_ROWS = GEM + 3;     // their rows
item::itemTableEntry *gems[20];                 // the first of each kind
int gemKinds = 0, gem = 0, quality = 2;
bool isGem(item::itemTableEntry *e) { return e->name && e->flags2 & 0x800000000LL; }
int qualities()
{
    for (item::itemTableEntry *e = item::itemTable; !gemKinds || e != item::itemTable; e++) {
        if (!e->name || gemKinds == 20)
            break;
        if (isGem(e) && e->level == 3)
            gems[gemKinds++] = e;
    }
    int n = 1;
    while (isGem(gems[gem] + n) && gems[gem][n].level > 3)
        n++;
    return n;
}
void makeOne(int row, item::description *d)     // what this row is about
{
    const int n = row < GEM ? 0 : qualities();
    item::create(row < GEM ? (char *)potions[row / 2].sorts[sort[row / 2]] : gems[gem][quality < n ? quality : n - 1].name, d, 0, 0);
    d->quantity = 1;
}
int countPotions(PlayerGold *g, item::description *d, int *last)
{
    ItemPage &page = g->pages[(int)d->entry->category];
    int all = 0;
    for (int i = 0; i < page.used; i++)
        if (page.slots[i].entry == d->entry)
            all += page.slots[i].quantity, *last = i;
    return all;
}
void changePotions(int p, int row, int by)
{
    PlayerGold *g = &player[p];
    const int kind = row / 2;
    if (row == GEM) {
        qualities(), gem = (gem + by + gemKinds) % gemKinds;
        return;
    }
    if (row == QUALITY) {
        const int n = qualities();
        quality = within(quality < n ? quality : n - 1, by, 0, n - 1);
        return;
    }
    if (row < GEM && row % 2 == 0) {
        sort[kind] = (sort[kind] + by + potions[kind].sizes) % potions[kind].sizes;
        return;
    }
    item::description d;
    makeOne(row, &d);
    const int page = d.entry->category;
    int at = -1;
    const int have = countPotions(g, &d, &at);
    if (by > 0 && have < MOST_POTIONS) {
        if (g->carry.weight + item::getWeight(&d) >= g->carry.maxWeight)
            said = "That is too heavy: more strength, or less in the bags.";
        else if (at >= 0)
            g->pages[page].slots[at].quantity++;
        else if (addItemToInventory(p, &d, 0) < 0)
            said = "The bag is full. Sell or drop something first.";
    } else if (by < 0 && have > 0 && --g->pages[page].slots[at].quantity <= 0)
        removeItemFromInventory(p, at, page, 0);
    playerRecomputeWeight(p), playerGetPotionsLeft(p, 0), playerGetPotionsLeft(p, 1);
}

// Takes off what the player may not use any more: the game would try to put it on again in every picture
void takeOff(int p)
{
    PlayerGold *g = &player[p];
    for (int i = 0; i < 16; i++)
        if (g->equipped[i] && inventoryCheckWieldingStatus(p, g->equipped[i]))
            unequipItem(p, g->equipped[i]);
    for (int i = 0; i < 3; i++)                 // and what is put away
        if (g->weaponSets[i] && inventoryCheckWieldingStatus(p, g->weaponSets[i]))
            g->weaponSets[i] = 0;
}

// ---------------------------------------------------------------- what the menu asks for
struct Change { int player, page, row, by; } changes[16];
int waiting = 0;
bool saves = false;

void change(const Change &c)
{
    PlayerGold *g = &player[who];
    const int by = c.by ? c.by : 1;
    if (c.page != 2)
        looksAt = -1;                           // now other things may fit
    if (c.page == 0) {
        const float health = g->hpv.maxHp, energy = g->energy.max;
        switch (c.row) {
        case 0:
            for (int n = 0; n < 4; n++)
                if (who = (who + by + 4) % 4, can(who))
                    break;
            return;
        case 1: setLevel(g, within(g->level, by, 1, MOST_LEVEL)); break;
        case 2: case 3: case 4: case 5: g->baseAttr[c.row - 2] = within(g->baseAttr[c.row - 2], by, 5, 500); break;
        case 6: g->abilityPoints = within(g->abilityPoints, by, 0, MOST_POINTS); break;
        case 7: g->skillPoints = within(g->skillPoints, by, 0, 999); break;
        case 8: g->gold = within(g->gold, by * 500, 0, 9999999); break;
        }
        g->pointsSpent = !g->abilityPoints;     // whether the game's own page for them comes up
        playerRecomputeAbilityModifiers(), takeOff(who);
        if (g->hpv.maxHp > health)              // as with a level that was earned
            g->hp += g->hpv.maxHp - health;
        if (g->energy.max > energy)
            g->energy.current += g->energy.max - energy;
    } else if (c.page == 1) {
        const Entry &e = trees[g->charClass][c.row];
        setRank(who, e, within(rankOf(who, e), by, 0, MOST_RANK));
        playerRecomputeAbilityModifiers(), takeOff(who);
    } else if (c.page == 3) {
        changeMagic(g, c.row, by);
        playerRecomputeWeight(who), playerRecomputeAbilityModifiers(), takeOff(who);
    } else if (c.page == 4)
        changePotions(who, c.row, by);
    else if (c.row < PLACES) {
        if (looksAt != c.row || looksFor != who)
            look(who, c.row);
        if (c.by)
            seen = seen < 0 ? (c.by > 0 ? (fitting > 1 ? 1 : 0) : fitting - 1) : (seen + c.by + fitting) % fitting;
        else if (seen >= 0)
            putOn(who, c.row);
    }
}
void step()
{
    engineRemoveTask(step);
    const int n = waiting;
    waiting = 0;
    for (int i = 0; i < n && ready(); i++)
        if (changes[i].player == who)
            said = "", saidOf = changes[i].page * 32 + changes[i].row, change(changes[i]);
    if (saves && ready())
        updateRamSlot(0, 0), characterSaves(ramSlot, sizeof ramSlot);
    saves = false;
}
CharacterRow *add(CharacterRow *r, const char *name, const char *about)
{
    strncpy(r->name, name, sizeof r->name - 1), strncpy(r->about, about, sizeof r->about - 1);
    return r;
}
}

bool characterOpens(int player)
{
    who = player, waiting = 0, looksAt = -1, seen = -1, said = "", saidOf = -1;
    for (int n = 0; n < 4 && !can(who); n++)
        who = (who + 1) % 4;
    return ready();
}

void characterSave()
{
    saves = true;
    engineAddTask(step, 0x32, (char *)"characterEditor", 1);
}

static void balance()
{
    engineRemoveTask(balance);
    playerRecomputeAbilityModifiers();
}
bool characterBalance()
{
    if (!gameIsFree())
        return false;
    engineAddTask(balance, 0x32, (char *)"balance", 1);
    return true;
}

void characterChange(int page, int row, int by)
{
    if (waiting < 16)
        changes[waiting].player = who, changes[waiting].page = page, changes[waiting].row = row, changes[waiting++].by = by;
    engineAddTask(step, 0x32, (char *)"characterEditor", 1);
}

int characterRows(int page, CharacterRow *rows, int most)
{
    if (!ready())
        return 0;
    PlayerGold *g = &player[who];
    memset(rows, 0, sizeof *rows * most);
    int n = 0;
    char text[400];
    if (page == 0) {
        snprintf(rows[n].value, 128, "%s, %s", g->name, classNames[g->charClass]);
        add(&rows[n++], "Who", "With several players: who is changed. Nothing here is kept until you save.");
        snprintf(rows[n].value, 128, "%d", g->level);
        add(&rows[n++], "Level", "1 to 50. A higher one brings the same points as a level that was earned. A lower one takes back those that are not spent yet.");
        static const char *const names[] = {"Strength", "Intelligence", "Dexterity", "Stamina"};
        static const char *const abouts[] = {"Damage in close combat, and how much you can carry.", "Mana for spells and special attacks.", "Armor, and the damage of bows.", "Health."};
        for (int i = 0; i < 4; i++) {
            snprintf(rows[n].value, 128, g->attr[i] != g->baseAttr[i] ? "%d (%d with equipment)" : "%d", g->baseAttr[i], g->attr[i]);
            add(&rows[n++], names[i], abouts[i]);
        }
        snprintf(rows[n].value, 128, "%d", g->abilityPoints);
        add(&rows[n++], "Attribute points", "To spend in the game.");
        snprintf(rows[n].value, 128, "%d", g->skillPoints);
        add(&rows[n++], "Skill points", "To spend in the game, in the tree of your skills.");
        snprintf(rows[n].value, 128, "%d", g->gold);
        add(&rows[n++], "Gold", "In steps of 500.");
    } else if (page == 1) {
        for (const Entry *e = trees[g->charClass]; e->level && n < most; e++) {
            char name[64], key[80];
            if (e->skill >= 0)
                snprintf(key, sizeof key, "%s_name", skills[e->skill]->name);
            else
                snprintf(key, sizeof key, "%s", gSkillTree[g->charClass].nodes[featNode(g, e->feat) < 0 ? 0 : featNode(g, e->feat)].name);
            gameText(name, sizeof name, textGetString(key));
            if (e->skill >= 0)
                snprintf(key, sizeof key, "%s_desc", skills[e->skill]->name);
            else
                strcat(key, "Desc");
            gameText(text, sizeof text - 60, textGetString(key));
            snprintf(text + strlen(text), 60, " The game asks for level %d.", e->level + rankOf(who, *e));
            snprintf(rows[n].value, 128, "%d", rankOf(who, *e));
            add(&rows[n++], name, text);
        }
    } else if (page == 3) {
        item::description *d = worn(g, magicOn);
        if (!d)
            nextWorn(g, 1), d = worn(g, magicOn);
        if (d)
            nameOf(d, text, sizeof text);
        snprintf(rows[n].value, 128, "%s", d ? text : "Nothing");
        add(&rows[n++], "Item", "What you wear or hold now. The program changes this one item.");
        for (int i = 0; d && i < 8; i++) {
            const item::attribute &a = d->attributes[i / 2];
            const Power *p = powerOf(d, a.type);
            char name[20];
            snprintf(name, sizeof name, i % 2 ? "Strength %d" : "Power %d", i / 2 + 1);
            if (i % 2 && p)
                strengthOf(p, a, rows[n].value, 128);
            else
                strcpy(rows[n].value, i % 2 ? "\u2013" : p ? p->name : a.type >= 0 ? "a requirement" : "Nothing");
            if (rows[n].value[0] >= 'a' && rows[n].value[0] <= 'z')
                rows[n].value[0] -= 32;
            add(&rows[n], name, *said && saidOf == 3 * 32 + n ? said : i % 2 ? (p && p->type == 38 ? "It makes the enemy ill. The game does not look at how much." : "How much of it.") : p || a.type < 0 ? "An item has room for four, each of them once. Weapons, armor and jewels can have different ones."
                                                                              : "The item asks for a level, an attribute or a class. Another power in its place takes that away.");
            n++;
        }
    } else if (page == 4)
        for (; n < BAG_ROWS; n++) {
            const bool number = n < GEM ? n % 2 : n == GEMS;
            item::description d;
            makeOne(n, &d);
            int at;
            if (number)
                snprintf(rows[n].value, 128, "%d", countPotions(g, &d, &at));
            else if (n == QUALITY)
                snprintf(rows[n].value, 128, "%d of %d", int(d.entry - gems[gem]) + 1, qualities());
            else
                nameOf(&d, rows[n].value, 128);
            if (n >= GEM) {                     // the game's words for what it does
                static const char *const keys[] = {"WeaponTag", "%sweapdesc", "ArmorTag", "%sarmordesc"};
                text[0] = 0;
                for (int k = 0; k < 4; k++) {
                    char key[80], part[90];
                    snprintf(key, sizeof key, keys[k], gems[gem][2].name);
                    gameText(part, sizeof part, textGetString(key)), strcat(text, part), strcat(text, k == 1 ? ". " : k == 3 ? "." : "");
                }
            } else
                strcpy(text, number ? "In your bag, up to 99." : potions[n / 2].sizes > 1 ? "Left and right show the other sorts." : "The game calls it a gate scroll.");
            add(&rows[n], number ? "How many" : n == GEM ? "Gem" : n == QUALITY ? "Quality" : potions[n / 2].name, *said && saidOf == 4 * 32 + n ? said : text);
        }
    else
        for (; n < PLACES; n++) {
            const bool here = looksAt == n && looksFor == who && seen >= 0;
            item::description made, *d = worn(g, n);
            if (here && fits[seen])
                item::create(fits[seen]->name, &made, 0, isNamed(fits[seen])), d = &made;
            else if (here)
                d = 0;
            text[0] = 0;
            if (d)
                nameOf(d, rows[n].value, 128), describe(d, text, sizeof text - 120);
            else
                strcpy(rows[n].value, "Nothing");
            const bool why = *said && saidOf == 2 * 32 + n;
            strcat(text, why ? " " : n == SECOND && playerGetFeatRank(who, TWO_WEAPONS) <= 0 ? " Only for who has learned to fight with two weapons." : here ? " Push Cross or Enter to put it on. What you wear now goes into the bag." : " Left and right show what you can use now.");
            if (why)
                strcat(text, said);
            add(&rows[n], places[n].name, *text == ' ' ? text + 1 : text);
        }
    return n;
}
