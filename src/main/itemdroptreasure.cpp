// item::dropTreasure (main/item), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"


// What one that is killed leaves behind: gold, now and then arrows or a potion, seldom a combineable item, and an item that is thrown towards `angle`.
// `quality` (0 to 9) is the row of the table: how often the item is worth half, as much or three times as
// much; from then on it holds that worth.
void item::dropTreasure(Point3 pos, int angle, float height, float speed, float goldScale, float goldChance, float quality, float itemChance,
                        char *kind, int named)
{
    static float tab[12][3] = {
        {0.99f, 0.009f, 0.001f}, {0.9f, 0.09f, 0.01f}, {0.7f, 0.26f, 0.04f}, {0.5f, 0.43f, 0.07f},
        {0.3f, 0.6f, 0.1f},      {0.2f, 0.6f, 0.2f},   {0.1f, 0.5f, 0.4f},   {0.0f, 0.3f, 0.7f},
        {0.0f, 0.1f, 0.9f},      {0.0f, 0.0f, 1.0f},   {0.0f, 0.0f, 1.0f},   {0.0f, 0.0f, 1.0f},
    };
    if (nmPlayers > 1) {
        goldScale *= 2.0f;
        goldChance *= 1.5;
        itemChance *= 2.0f;
    }
    if (quality < 0.0f)
        quality = 0.0f;
    if (quality > 9.0f)
        quality = 9.0f;
    int row = (int)quality;
    float part = quality - row;
    float bad = tab[row][0] * (1.0f - part) + tab[row + 1][0] * part;
    float fair = tab[row][1] * (1.0f - part) + tab[row + 1][1] * part;
    float roll = syncRand() * (1.0f / 65536.0f);
    quality = 1.0f;
    if (roll < bad)
        quality = 0.5f;
    if (roll > bad + fair)
        quality = 3.0f;
    int piles = syncRand();
    if (piles < 61000)
        piles = 1;
    else if (piles < 64000)
        piles = 2;
    else
        piles = 3;
    goldScale *= gameTreasureRamp();
    while (piles) {
        if (syncRand() < goldChance * 65536.0f)
            dropGold(pos, (int)((int)((unsigned)syncRand() % 40 + 40) * goldScale * 0.035f));
        piles--;
    }
    if (syncRand() < ((nmPlayers - 1) * 0.05f + 0.125f) * 65536.0f) {
        int r = syncRand();
        description d;
        if (r < 8000)
            create("arrows", &d, -1, 0);
        else
            makeRandomPotion(&d);
        new (blockAlloc(sizeof(PhProp))) PhProp(pos + Point3(0.0f, 0.0f, height), "equipmnt.lmp", globalItem[getProxyMeshId(&d)].name0, globalItem[getProxyMeshId(&d)].name1, 1, 0x441, &d, 1.0f);
    }
    if (syncRand() < 655.36f) {
        description d;
        if (!kind) {
            if (!createRandomCombineableItem(&d, (int)worldDifficulty, 0))
                return;
        } else {
            if (!createRandomCombineableItem(&d, (int)worldDifficulty, kind))
                return;
        }
        new (blockAlloc(sizeof(PhProp))) PhProp(pos + Point3(0.0f, 0.0f, height), "equipmnt.lmp", globalItem[getProxyMeshId(&d)].name0, globalItem[getProxyMeshId(&d)].name1, 1, 0x441, &d, 1.0f);
    }
    if (syncRand() < itemChance * 65536.0f) {
        description d;
        float ramp = gameItemTreasureRamp();
        float value = quality * (syncRand() * (1.0f / 65536.0f) * 0.4f + 0.8f);
        quality = value * (ramp * 200.0f);
        int r = syncRand();
        if (r < 655.35f)
            quality *= 3.0f;
        else if (r < 3276.7498f)
            quality *= 2.0f;
        int level = (int)quality;
        int sort;
        if ((unsigned)syncRand() < 30000)
            sort = 0;
        else
            sort = (unsigned)syncRand() <= 59999 ? 1 : 2;
        if (syncRand() < 1966.08f || named) {
            if (!createNamedRandom(&d, level * 7, sort, (int)worldDifficulty))
                return;
        } else {
            if (!createRandom(&d, level, sort, -1, (int)worldDifficulty))
                return;
        }
        PhProp *p = new (blockAlloc(sizeof(PhProp))) PhProp(pos + Point3(0.0f, 0.0f, height), "equipmnt.lmp", globalItem[getProxyMeshId(&d)].name0, globalItem[getProxyMeshId(&d)].name1, 1, 0x441, &d, 1.0f);
        if (p) {
            int off = (syncRand() & 0x3FFF) - 0x2000;
            int dir = angle + off;
            Point3 way(icos(dir), isin(dir), 0.0f);
            p->speed.x = way.x * 24.0f * speed;
            p->speed.y = way.y * 24.0f * speed;
            p->initStuff(0x441);
        }
    }
}
