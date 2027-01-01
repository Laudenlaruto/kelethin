// objectFindEmptySpot (main/GameObject), on its own.
#include "gameobject.h"
#include "vec.h"

float worldTestForbidden(_worldHeader *w, Point3 at, float radius);
float worldFindHeight(_worldHeader *w, Point3 at, float radius);

inline float flatSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

// A direction by chance: a point of the unit ball.
inline Point3 randomInBall()
{
    float x, y, z;
    do {
        x = syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        y = syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        z = syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (x * x + y * y + z * z > 1.0f);
    Point3 v;
    v.z = z;
    v.y = y;
    v.x = x;
    return v;
}

// A place near `near` (within `radius`) where an object can stand: allowed, not much higher and with nothing within `room`. It tries 50; *found is whether
// one was good.
Point3 objectFindEmptySpot(Point3 near, int radius, int room, char *found)
{
    Point3 spot = near;
    int i;
    for (i = 0; i < 50; i++) {
        Point3 off = randomInBall() * (float)radius;
        off.z = 0.0f;
        if (worldTestForbidden(world, off + near, room) != 0.0f)
            continue;
        float z = worldFindHeight(world, off + near, room);
        if (z - near.z < 6.0f) {
            spot = near + off;
            spot.z = z;
            GameObject *there[128];
            objectFindInBox(spot - Point3(room, room, 100000.0f), spot + Point3(room, room, 100000.0f), there, 128);
            int k;
            for (k = 0; there[k]; k++) {
                if (there[k]->flags & 1)
                    continue;
                if (flatSq(there[k]->pos, spot) <= room * room + there[k]->radius * there[k]->radius)
                    break;
            }
            if (!there[k])
                break;
        }
    }
    if (found)
        *found = i != 50;
    return spot;
}
