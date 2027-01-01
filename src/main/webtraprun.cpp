// WebTrap::msg_run (main/Web), on its own.
#define WEBTRAP_RUN             // its declaration in gameobject.h
#include "gameobject.h"
#include "creature.h"
#include "net.h"
#include "player.h"
#include "monsters.h"
#include "list.h"
#include "vec.h"

float worldHitscanWithObjects(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who, GameObject **hit, int a, int b);
extern _worldHeader *world;

inline float distance2(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

inline void normalize(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

// A web between two points. It catches the first creature that is not a spider itself and holds it; a player tears it by running. When it is over its
// two halves draw back to their ends.
void WebTrap::msg_run()
{
    if (!f4C) {
        GameObject *hit = this;
        Point3 from(pos.x, pos.y, pos.z + 24.0f);
        Point3 way = f54 - pos;
        do {
            float t = worldHitscanWithObjects(world, from, way, 1200.0f, hit, &hit, 0, 0);
            if (hit && (hit->flags & 0x60) && typeid(*hit) != typeid(BlackWidow) && typeid(*hit) != typeid(SpiderQueen)) {
                f4C = 1;
                f60 = pos + way * t;
                f98 = 4;
                listOnewayLink(&f88, LINKS(hit), hit);
                hit = 0;
            }
            from = from + way * t;
            way = f54 - from;
        } while (hit);
    }
    if (f4C && !f88.first) {
        f50 = 0;
    } else if (f88.first) {
        if (f9C < ((GameObject *)f88.first->object)->radius)
            f9C += 0.5f;
        if (f84 == 50 && (((GameObject *)f88.first->object)->flags & 0x20)) {
            ((Creature *)f88.first->object)->slideSpeed = distance2(((GameObject *)f88.first->object)->pos, f60) * 3.0f;
            ((Creature *)f88.first->object)->hurtDir = -0x4000 - iatan2(((GameObject *)f88.first->object)->pos.x - f60.x, ((GameObject *)f88.first->object)->pos.y - f60.y);
        } else if (f84 == 49 && (((GameObject *)f88.first->object)->flags & 0x20)) {
            ((Creature *)f88.first->object)->slideSpeed = 0.0f;
        }
        if (f94 < frameNm && (((GameObject *)f88.first->object)->flags & 0x40) && ((Player *)f88.first->object)->action == PLAYER_ATTACKING) {
            if (f98 >= 2)
                f98--;
            else
                f50 = 0;
            f94 = frameNm + 17;
        }
    }
    if (frameNm < f50 || f50 == -1) {
        if (f4C && f88.first)
            f6C = ((GameObject *)f88.first->object)->pos;
        else
            f6C = (pos + f54) * 0.5f;
        f78 = f6C;
    } else {
        Point3 way = f6C - pos;
        normalize(way);
        way *= 900.0f;
        f6C.x -= way.x * (1.0f / 60.0f);
        f6C.y -= way.y * (1.0f / 60.0f);
        f6C.z -= way.z * (1.0f / 60.0f);
        way = f78 - f54;
        normalize(way);
        way *= 900.0f;
        f78.x -= way.x * (1.0f / 60.0f);
        f78.y -= way.y * (1.0f / 60.0f);
        f78.z -= way.z * (1.0f / 60.0f);
    }
    if (f84 > 0)
        f84--;
    if (frameNm < f50 || f50 == -1) {
        f84 = 50;
        if (f90 < 70)
            f90 += 2;
    } else {
        if (f90 > 0)
            f90 -= 2;
        else
            f90 = 0;
    }
    if (f84 <= 0)
        delete this;
}
