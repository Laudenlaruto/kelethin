#pragma once

enum How { RANDOM, NAMED, DROP, POTION };

// What the game is asked for...
struct Wish {
    int how, maxValue, kind, suffixMode, level;
    unsigned random;                    // the state of the synchronised random generator
    int players, classes[4];
};

// ... and what it made.
struct Item {
    int result, table, index;           // table: 0 the ordinary items, 1 the named ones, -1 none
    const char *name, *prefixName, *suffixName;
    int quantity;
    long long flags;
    int sockets[8], prefix, suffix, type[4], value[4][3];
    int price, armorBonus, attackBonus, damageLow, damageHigh;
    float weight;
    unsigned randomAfter;
};

extern "C" void makeItem(const Wish &wish, Item &item);
