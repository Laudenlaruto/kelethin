// The game's side of the item test: compiled like the game, with its own headers.
#include "../../src/main/gameobject.h"
#include "../../src/main/net.h"
#include "itemtest.h"

extern int nmPlayers;

static void show(const item::description &d, int result, bool made, Item &out)
{
    out.result = result;
    out.randomAfter = syncRandState;
    out.table = -1;
    if (!made)
        return;
    item::itemTableEntry *e = d.entry;
    out.table = e >= item::namedItemTable && e < item::namedItemTable + 733;
    out.index = (int)(e - (out.table ? item::namedItemTable : item::itemTable));
    out.name = e->name;
    out.quantity = d.quantity;
    out.flags = d.flags;
    for (int i = 0; i < 4; i++) {
        out.sockets[i] = d.pad10[i];
        out.sockets[4 + i] = d.pad18[i];
        out.type[i] = d.attributes[i].type;
        out.value[i][0] = d.attributes[i].value;
        out.value[i][1] = d.attributes[i].v1;
        out.value[i][2] = d.attributes[i].v2;
    }
    out.prefix = d.prefix;
    out.suffix = d.suffix;
    out.prefixName = d.prefix != 0xFF ? item::prefixTable[d.prefix].name : 0;
    out.suffixName = d.suffix != 0xFF ? item::suffixTable[d.suffix].name : 0;
    item::description *p = (item::description *)&d;
    out.price = item::getValue(p);
    out.weight = item::getWeight(p);
    out.armorBonus = item::getArmorBonus(p);
    out.attackBonus = item::getAttackBonus(p);
    item::getDamageRange(p, &out.damageLow, &out.damageHigh);
}

extern "C" void makeItem(const Wish &w, Item &out)
{
    static item::description d;
    d = item::description();
    d.entry = (item::itemTableEntry *)0;
    syncRandState = w.random;
    nmPlayers = w.players;
    for (int i = 0; i < 4; i++)
        player[i].charClass = w.classes[i];
    int result = 1;
    switch (w.how) {
    case RANDOM: result = item::createRandom(&d, w.maxValue, w.kind, w.suffixMode, w.level); break;
    case NAMED: result = item::createNamedRandom(&d, w.maxValue, w.kind, w.level); break;
    case DROP: result = item::createRandomByDropLevel(&d, w.level, 0); break;
    case POTION: item::makeRandomPotion(&d); break;
    }
    show(d, result, w.how == DROP ? (item::itemTableEntry *)d.entry != 0 : result != 0, out);
}
