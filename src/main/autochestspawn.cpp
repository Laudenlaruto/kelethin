// AutoChest::spawnItems (main/AutoProp), on its own.
#include "autoprop.h"
#include "gameobject.h"
#include "vec.h"

extern int levelFlags;
float gameItemTreasureRamp();

// Throws item `d` out of the chest as a prop, at a random heading around the chest's (as Chest does, container.cpp).
static inline void chestThrowItem(AutoChest *c, item::description *d)
{
    PhProp *p = new (blockAlloc(sizeof(PhProp))) PhProp(c->pos + Point3(0.0f, 0.0f, 12.0f), "equipmnt.lmp", item::globalItem[item::getProxyMeshId(d)].name0,
                       item::globalItem[item::getProxyMeshId(d)].name1, 1, 0x441, d, 1.0f);
    if (p) {
        int a = ((int)c->eRand() & 0x3FFF) - 0x2000;
        Point3 v(icos(c->heading + a), isin(c->heading + a), 0.0f);
        p->speed.x = v.x * 24.0f;
        p->speed.y = v.y * 24.0f;
        p->initStuff(0x441);
    }
}

// Throws out what the chest holds: the items that it names, a number of potions and random treasure. One that names no treasure
// (and is not of the kind without, noTreasure) drops some by chance; one without potions may still hold arrows or a potion.
void AutoChest::spawnItems()
{
    for (int i = 0; findTagString("item", i); i++) {
        item::description d;
        item::create(findTagString("item", i), &d, -1, 0);
        chestThrowItem(this, &d);
    }
    int potions = 0;
    for (int i = 0; i < findTagInt("potions", 0); i++) {
        potions = 1;
        item::description d;
        item::makeRandomPotion(&d);
        chestThrowItem(this, &d);
    }
    int treasure = 0;
    for (int i = 0; findTagString("random", i); i++) {
        treasure = 1;
        item::description d;
        float value = findTagFloat("random", i) * gameItemTreasureRamp();
        value *= ((float)(int)eRand() * 0.0000152587890625f * 0.1f + 0.95f) * 300.0f;
        if (levelFlags & 0x10000)
            value += value;
        if (levelFlags & 0x8000)
            value += value;
        static int catgry[] = {0, 1, 2};
        if (item::createRandom(&d, (int)value, catgry[eRand() % 3], -1, 1))
            chestThrowItem(this, &d);
    }
    if (!treasure && !noTreasure) {
        item::dropTreasure(pos, heading, 36.0f, 2.0f, 0.0f, 0.0f, 2.5f, 0.75f, 0, 0);
        item::dropTreasure(pos, heading, 36.0f, 2.0f, 0.0f, 0.0f, 3.5f, 0.02f, 0, 0);
        item::dropTreasure(pos, heading, 36.0f, 2.0f, 0.0f, 0.0f, 4.5f, 0.005f, 0, 0);
    }
    if (!potions && !noTreasure) {
        item::description d;
        int chance = eRand();
        int found = 0;
        if (chance < 5000) {
            item::create("arrows", &d, -1, 0);
            found = 1;
        } else if (chance < 20000) {
            item::makeRandomPotion(&d);
            found = 1;
        }
        if (found)
            chestThrowItem(this, &d);
    }
}
