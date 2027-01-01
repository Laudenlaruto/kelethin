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
void inventorySwitchDualWield(int p, item::description *d);
void resetPlayerAnimations(int p);
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void engineRemoveTask(void (*task)());

namespace {
int who = 0;                                    // the player who is changed
const char *said = "";                          // why the last change did not happen, in the equipment's row saidOf
int saidOf = -1;
const int MOST_LEVEL = 50, MOST_RANK = 20, MOST_POINTS = 200;     // (a byte holds the attribute points, and every level earned adds to them)

int within(int v, int by, int low, int high) { return v + by < low ? low : v + by > high ? high : v + by; }
bool can(int p)
{
    return p < nmPlayers && player[p].creature && player[p].hp > 0 && netPlayerIsLocal(p);
}
// Not while the game shows a menu of its own, which has its own view of the character
bool ready()
{
    if (netNetworkMode || frontEndRunning || coreLoading || gamePause || interfaceOn || cutMode || DLG_Active())
        return false;
    return can(who);                            // (nobody else when he dies: a key may still be held)
}

void utf8(char *to, int room, const unsigned short *from)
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
void nameOf(item::description *d, char *to, int room) { utf8(to, room, item::getName(d, 1)); }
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
// What is special about it, in words. By the numbers that item::create() gives; what an item asks for (14 to 19, 39, 40) decides what is listed at all
void powers(item::description *d, char *to, int room)
{
    static const char *const words[] = {"resist fire %d", "resist cold %d", "resist poison %d", "resist disease %d", "resist magic %d", "health %d", "energy %d", "strength %d", "intelligence %d", "dexterity %d",
        "stamina %d", "health comes back %d", "energy comes back %d", "armor %d", 0, 0, 0, 0, 0, 0, "attack speed %d", "fire damage %d to %d", "cold damage %d to %d", "poison damage %d to %d",
        "shock damage %d to %d", "damage to insects %d to %d", "destroys insects %d", "damage to the undead %d", "destroys the undead %d", "critical hits %d", "resist stun %d", "fire burst %d, %d to %d",
        "frost burst %d, %d to %d", "poison burst %d, %d", "lightning burst %d, %d to %d", "more damage %d", "weight %d", "price %d", "disease damage %d to %d"};
    int n = 0;
    to[0] = 0;
    for (int i = 0; i < 4; i++) {
        const item::attribute &a = d->attributes[i];
        if (a.type < 0 || a.type >= int(sizeof words / sizeof *words) || !words[a.type] || n > room - 60)
            continue;
        n += snprintf(to + n, room - n, ", "), n += snprintf(to + n, room - n, words[a.type], a.value, a.v1, a.v2);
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
    } else if (c.row < PLACES) {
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
            said = "", saidOf = changes[i].row, change(changes[i]);
}
CharacterRow *add(CharacterRow *r, const char *name, const char *about)
{
    strncpy(r->name, name, sizeof r->name - 1), strncpy(r->about, about, sizeof r->about - 1);
    return r;
}
}

void characterOpens()
{
    waiting = 0, looksAt = -1, seen = -1, said = "", saidOf = -1;
    for (int n = 0; n < 4 && !can(who); n++)
        who = (who + 1) % 4;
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
        static const char *const classes[] = {"Barbarian Warrior", "Erudite Cleric", "Dark Elf Shadow Knight", "Wood Elf Ranger", "High Elf Wizard"};
        snprintf(rows[n].value, 128, "%s, %s", g->name, classes[g->charClass]);
        add(&rows[n++], "Who", "With several players: who is changed. Nothing here is kept until you save at a pillar; save as a new game to keep the old character, too.");
        snprintf(rows[n].value, 128, "%d", g->level);
        add(&rows[n++], "Level", "1 to 50. A higher one brings the same points as a level that was earned. A lower one takes back those that are not spent yet.");
        static const char *const names[] = {"Strength", "Intelligence", "Dexterity", "Stamina"};
        static const char *const abouts[] = {"Damage in close combat, and how much you can carry.", "Energy for spells and special attacks.", "Armor, and the damage of bows.", "Health."};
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
            utf8(name, sizeof name, textGetString(key));
            if (e->skill >= 0)
                snprintf(key, sizeof key, "%s_desc", skills[e->skill]->name);
            else
                strcat(key, "Desc");
            utf8(text, sizeof text - 60, textGetString(key));
            snprintf(text + strlen(text), 60, " The game asks for level %d.", e->level + rankOf(who, *e));
            snprintf(rows[n].value, 128, "%d", rankOf(who, *e));
            add(&rows[n++], name, text);
        }
    } else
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
            const bool why = *said && saidOf == n;
            strcat(text, why ? " " : n == SECOND && playerGetFeatRank(who, TWO_WEAPONS) <= 0 ? " Only for who has learned to fight with two weapons." : here ? " Push Cross or Enter to put it on. What you wear now goes into the bag." : " Left and right show what you can use now.");
            if (why)
                strcat(text, said);
            add(&rows[n], places[n].name, *text == ' ' ? text + 1 : text);
        }
    return n;
}
