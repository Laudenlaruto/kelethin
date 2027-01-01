// item::dropGold (main/item), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

float worldFindHeight(_worldHeader *w, Point3 at, float reach);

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

// Drops `amount` of gold near `pos`, where the floor is about as high.
void item::dropGold(Point3 pos, int amount)
{
    if (amount <= 0)
        return;
    for (int i = 0; i < 10; i++) {
        Point3 off = randomInBall() * 12.0f * 3.0f;
        off.z = 0.0f;
        float z = worldFindHeight(world, off + pos, 12.0f);
        if (fabsf(z - pos.z) < 6.0f) {
            pos += off;
            pos.z = z;
            break;
        }
    }
    new (blockAlloc(sizeof(Gold))) Gold(pos, amount);
}
