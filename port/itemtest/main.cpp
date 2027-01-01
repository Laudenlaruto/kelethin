// Items made by the game's code on this machine and, from the same random numbers, by the PS2's own instructions (port/ee): every field must be the same.
//   itemtest <SLUS_205.65> [items] [run] [show]      run: another number, other items; show: print the first ones
#include "itemtest.h"
#include "../data/data.h"
#include "../data/functions.h"
#include "../ee/ee.h"
#include "../platform/platform.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static unsigned long long state = 88172645463325252ull;
static unsigned next() { state ^= state << 13; state ^= state >> 7; state ^= state << 17; return unsigned(state >> 16); }

struct Reference {
    EE ee;
    uint32_t make[4], value, weight, armor, attack, damage, random, players, player, items, named;
    static const uint32_t OUT = 0x1E00000, LOW = OUT + 0x80, HIGH = OUT + 0x84;     // free memory

    uint32_t need(const char *name)
    {
        uint32_t a = ee.find(name);
        if (!a) {
            printf("%s is not in the executable\n", name);
            exit(1);
        }
        return a;
    }
    explicit Reference(const char *path) : ee(path)
    {
        ee.limit = 200000000;
        make[RANDOM] = need("createRandom__4itemPQ24item11descriptioniiii");
        make[NAMED] = need("createNamedRandom__4itemPQ24item11descriptioniii");
        make[DROP] = need("createRandomByDropLevel__4itemPQ24item11descriptionsi");
        make[POTION] = need("makeRandomPotion__4itemPQ24item11description");
        value = need("getValue__4itemPQ24item11description");
        weight = need("getWeight__4itemPQ24item11description");
        armor = need("getArmorBonus__4itemPQ24item11description");
        attack = need("getAttackBonus__4itemPQ24item11description");
        damage = need("getDamageRange__4itemPQ24item11descriptionPiT2");
        random = need("syncRandState");
        players = need("nmPlayers");
        player = need("player");
        items = need("_4item$itemTable");
        named = need("_4item$namedItemTable");
    }
    int call(uint32_t f, std::initializer_list<int64_t> a)
    {
        uint64_t v[8];
        int n = 0;
        for (int64_t x : a)
            v[n++] = uint64_t(x);
        ee.call(f, v, n, nullptr, 0);
        return int(ee.r[2].lo);
    }
    bool run(const Wish &w, Item &o)
    {
        memset(&ee.at<char>(OUT), 0, 0x100);
        ee.at<unsigned>(random) = w.random;
        ee.at<int>(players) = w.players;
        for (int i = 0; i < 4; i++)
            ee.at<int>(player + i * 0x5DB0 + 0x50) = w.classes[i];
        switch (w.how) {
        case RANDOM: o.result = call(make[RANDOM], {OUT, w.maxValue, w.kind, w.suffixMode, w.level}); break;
        case NAMED: o.result = call(make[NAMED], {OUT, w.maxValue, w.kind, w.level}); break;
        case DROP: o.result = call(make[DROP], {OUT, w.level, 0}); break;
        case POTION: call(make[POTION], {OUT}); o.result = 1; break;
        }
        if (ee.error)
            return false;
        o.randomAfter = ee.at<unsigned>(random);
        o.table = -1;
        uint32_t e = ee.at<uint32_t>(OUT);
        if (w.how == DROP ? !e : !o.result)                             // createRandomByDropLevel always says 0
            return true;
        o.table = e < items;                                            // the named ones come first in the executable
        o.index = int(e - (o.table ? named : items)) / 64;
        o.quantity = ee.at<short>(OUT + 4);
        o.flags = ee.at<long long>(OUT + 8);
        for (int i = 0; i < 8; i++)
            o.sockets[i] = ee.at<short>(OUT + 0x10 + 2 * i);
        o.prefix = ee.at<uint8_t>(OUT + 0x20);
        o.suffix = ee.at<uint8_t>(OUT + 0x21);
        for (int i = 0; i < 4; i++) {
            o.type[i] = ee.at<short>(OUT + 0x24 + 8 * i);
            for (int k = 0; k < 3; k++)
                o.value[i][k] = ee.at<short>(OUT + 0x26 + 8 * i + 2 * k);
        }
        o.price = call(value, {OUT});
        call(weight, {OUT});
        o.weight = ee.f[0];
        o.armorBonus = call(armor, {OUT});
        o.attackBonus = call(attack, {OUT});
        call(damage, {OUT, LOW, HIGH});
        o.damageLow = ee.at<int>(LOW);
        o.damageHigh = ee.at<int>(HIGH);
        return !ee.error;
    }
};

static std::string difference(const Item &a, const Item &b)
{
    char t[120];
#define SAME(field, format) if (a.field != b.field) { snprintf(t, sizeof t, #field " " format ", the PS2 has " format, a.field, b.field); return t; }
    SAME(result, "%d") SAME(randomAfter, "%#x") SAME(table, "%d")
    if (a.table < 0)
        return "";
    SAME(index, "%d") SAME(quantity, "%d") SAME(flags, "%#llx") SAME(prefix, "%d") SAME(suffix, "%d")
    for (int i = 0; i < 8; i++)
        SAME(sockets[i], "%d")
    for (int i = 0; i < 4; i++) {
        SAME(type[i], "%d")
        if (a.type[i] == -1)
            continue;                                                   // a free place: what else is in it was never set
        for (int k = 0; k < 3; k++)
            SAME(value[i][k], "%d")
    }
    SAME(price, "%d") SAME(weight, "%.9g") SAME(armorBonus, "%d") SAME(attackBonus, "%d") SAME(damageLow, "%d") SAME(damageHigh, "%d")
    return "";
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    data::function = gameFunction;
    if (argc < 2 || !data::load(argv[1])) {
        for (auto &p : data::problems)
            printf("  %s\n", p.c_str());
        return 1;
    }
    Reference ps2(argv[1]);
    int count = argc > 2 ? atoi(argv[2]) : 200, shown = argc > 4 ? 12 : 0, different = 0, none = 0, made[4] = {}, seen[2][1024] = {};
    for (int i = argc > 3 ? atoi(argv[3]) : 0; i > 0; i--)
        for (int k = 0; k < 1000003; k++)
            next();
    for (int n = 0; n < count; n++) {
        Wish w{};
        w.how = n % 8 < 5 ? RANDOM : n % 8 < 7 ? NAMED : n % 16 == 7 ? DROP : POTION;
        w.level = 1 + next() % 60;
        w.maxValue = next() % 4 ? 100 << next() % 12 : 0x7FFFFFFF;
        w.kind = int(next() % 4) - 1;
        w.suffixMode = int(next() % 3) - 1;
        w.random = next();
        w.players = 1 + next() % 4;
        for (int &c : w.classes)
            c = next() % 5;
        Item a{}, b{};
        {
            PS2Numbers numbers;
            makeItem(w, a);
        }
        if (!ps2.run(w, b)) {
            printf("the reference stopped at item %d: %s\n", n, ps2.ee.error);
            return 1;
        }
        std::string d = difference(a, b);
        if (!d.empty() && different++ < 10)
            printf("item %d (how %d, level %d, at most %d, kind %d, suffix %d, random %#x, %s): %s\n", n, w.how, w.level, w.maxValue, w.kind, w.suffixMode, w.random, a.name ? a.name : "none", d.c_str());
        if (a.table < 0) {
            none++;
            continue;
        }
        made[w.how]++;
        seen[a.table][a.index]++;
        if (shown && shown--) {
            printf("  level %2d: %s%s%s%s%s, worth %d", w.level, a.prefixName ? a.prefixName : "", a.prefixName ? " " : "", a.name, a.suffixName ? " of " : "", a.suffixName ? a.suffixName : "", a.price);
            if (a.damageHigh)
                printf(", damage %d-%d", a.damageLow, a.damageHigh);
            printf(", weight %g\n", a.weight);
        }
    }
    // a mistake that must be noticed: one more point of damage on every item
    int noticed = 0, tried = 0;
    for (int n = 0; n < 20; n++) {
        Wish w{RANDOM, 0x7FFFFFFF, 0, 1, 30, next(), 1, {}};
        Item a{}, b{};
        PS2Numbers numbers;
        makeItem(w, a);
        if (a.table < 0 || !ps2.run(w, b))
            continue;
        tried++;
        a.damageHigh++;
        noticed += !difference(a, b).empty();
    }
    if (!tried || noticed != tried) {
        printf("a mistake made on purpose was NOT noticed (%d of %d)\n", noticed, tried);
        return 1;
    }
    int kinds = 0;
    for (auto &t : seen)
        for (int c : t)
            kinds += c != 0;
    printf("%d wishes: %d random items, %d named, %d by level, %d potions, %d times nothing fitted; %d different items of the tables\ndifferent from the PS2: %d\n", count, made[0], made[1], made[2],
           made[3], none, kinds, different);
    return different != 0;
}
