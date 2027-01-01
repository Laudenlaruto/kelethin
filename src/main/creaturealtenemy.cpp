// Creature::alternateEnemyInZone (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "net.h"
#include "vec.h"

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}

inline float distance2(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

// Whom else it can strike in the zone (between minR and maxR, `zone` to both sides of `dir`), with nothing between them: for one that is charmed the best
// of its enemies, for the others the nearest player.
GameObject *Creature::alternateEnemyInZone(float minR, float maxR, short dir, short zone)
{
    GameObject *best = 0;
    if (charmTimer) {
        GameObject *found[128];
        float nearest = maxR * maxR;
        float reach = maxR * 1.4;
        int most = 0;
        Point3 lo(pos.x - reach, pos.y - reach, pos.z - reach);
        Point3 hi(pos.x + reach, pos.y + reach, pos.z + reach);
        objectFindInBox(lo, hi, found, 128);
        for (int i = 0; found[i]; i++) {
            int worth = isEnemy(found[i]);
            if (!worth)
                continue;
            float far = distanceSq(pos, found[i]->pos);
            if (far < minR * minR)
                continue;
            Point3 way;
            way.x = found[i]->pos.x - pos.x;
            way.y = found[i]->pos.y - pos.y;
            way.z = found[i]->pos.z + found[i]->height * 0.5f - (pos.z + height * 0.5f);
            short to = 0x4000 - iatan2(way.x, way.y);
            int off = (short)(to - dir);
            off = off < 0 ? -off : off;
            if (off > zone)
                continue;
            Point3 from = pos;
            from.z += height;
            float t = worldHitscan(world, from, way, 1.1f, 3);
            if (t >= 0.0f && t <= 1.0f)
                continue;
            if (far < nearest)
                worth++;
            if (hurtBy.first && found[i] == hurtBy.first->object)
                worth++;
            if (enemies.first && found[i] == enemies.first->object)
                worth++;
            bool better = worth > most || (worth == most && far < nearest);
            if (better) {
                best = found[i];
                nearest = far;
                most = worth;
            }
        }
    } else {
        float nearest = maxR;
        for (int i = 0; i < nmPlayers; i++) {
            if (!player[i].creature || (player[i].creature->flags & 8))
                continue;
            Point3 way;
            way.x = player[i].creature->pos.x - pos.x;
            way.y = player[i].creature->pos.y - pos.y;
            way.z = player[i].creature->pos.z + player[i].creature->height * 0.5f - (pos.z + height * 0.5f);
            short to = 0x4000 - iatan2(way.x, way.y);
            int off = (short)(to - dir);
            off = off < 0 ? -off : off;
            if (off < zone) {
                float far = distance2(pos, player[i].creature->pos);
                if (far < nearest && far < maxR + player[i].creature->radius && far >= minR - player[i].creature->radius) {
                    Point3 from = pos;
                    from.z += height;
                    float t = worldHitscan(world, from, way, 1.1f, 3);
                    if (t < 0.0f || t > 1.0f) {
                        nearest = far;
                        best = player[i].creature;
                    }
                }
            }
        }
    }
    return best;
}
