// Creature::updateEnemy (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "vec.h"

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}

// Picks whom to fight: the one it has, or who hurt it last, unless he is far from its home; else the best one it finds near its home.
void Creature::updateEnemy()
{
    if (processing)
        return;
    GameObject *enemy = 0;
    if (confuseTimer || (flags64 & 0x4000000)) {
        listDestroy(&enemies);
        enemies.first = 0;
        return;
    }
    if (enemies.first && isEnemy(firstEnemy())) {
        enemy = firstEnemy();
        float far = distanceSq(enemy->pos, pos);
        float fromHome = distanceSq(home, enemy->pos);
        if (lastHurtFrame <= frameNm - 480 && fromHome > homeRadius * homeRadius && fromHome > distanceSq(pos, home) &&
            far > enemy->radius + radius + 50.0f)
            enemy = 0;
    }
    if (!enemy && hurtBy.first && isEnemy((GameObject *)hurtBy.first->object)) {
        GameObject *o = (GameObject *)hurtBy.first->object;
        float fromHome = distanceSq(home, o->pos);
        if (fromHome > homeRadius * homeRadius * 0.707f) {
            enemy = o;
            float far = distanceSq(enemy->pos, pos);
            if (lastHurtFrame <= frameNm - 480 && fromHome > homeRadius * homeRadius && fromHome > distanceSq(pos, home) &&
                far > enemy->radius + radius + 50.0f)
                enemy = 0;
        }
    }
    if (!enemy || !((frameNm ^ frameSlot) & 0x1F)) {
        GameObject *found[128];
        float reach = homeRadius * 0.707f;
        Point3 lo(home.x - reach, home.y - reach, home.z - reach);
        Point3 hi(home.x + reach, home.y + reach, home.z + reach);
        objectFindInBox(lo, hi, found, 128);
        float nearest = homeRadius * homeRadius;
        int best = 0;
        for (int i = 0; found[i]; i++) {
            int worth = isEnemy(found[i]);
            if (!worth)
                continue;
            float far = distanceSq(pos, found[i]->pos);
            if (far < nearest)
                worth++;
            if (hurtBy.first && found[i] == hurtBy.first->object)
                worth++;
            if (enemies.first && found[i] == enemies.first->object)
                worth++;
            bool better = worth > best || (worth == best && far < nearest);
            if (better) {
                enemy = found[i];
                nearest = far;
                best = worth;
            }
        }
    }
    if (!enemy || (enemies.first && enemies.first->object != enemy)) {
        listDestroy(&enemies);
        enemies.first = 0;
    }
    if (enemy && !enemies.first)
        listOnewayLink(&enemies, LINKS(enemy), enemy);
}
