// LostSoul::msg_run (main/Container), on its own.
#include "gameobject.h"
#include "creature.h"
#include "light.h"
#include "vec.h"

void P_ExtendTrail(int id, Point3 at);

inline void normalize(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

inline void add(Point3 *sum, const Point3 &a, const Point3 &b)
{
    sum->x = a.x + b.x;
    sum->y = a.y + b.y;
    sum->z = a.z + b.z;
}

// Turns round and round (or, with straight, keeps its way and rises in its last half second) with a trail that winds about its way.
void LostSoul::msg_run()
{
    if (!straight) {
        heading += 500;
        velocity = Point3(icos(heading) * 240.0f, isin(heading) * 240.0f, 50.0f);
    } else if (endFrame - frameNm < 30.0) {
        velocity.z += 50.0f;
    }
    float r = 0.754f;
    int spin = 0x1AE0;
    move(velocity);
    Point3 at;
    Point3 side(velocity.y, -velocity.x, 0.0f);
    Point3 up(0.0f, 0.0f, 1.0f);
    normalize(side);
    side *= icos(frameNm * spin) * r;
    up *= isin(frameNm * spin) * r;
    add(&at, side, up);
    at += pos;
    P_ExtendTrail(trail, at);
    if (lit) {
        *(Point3 *)&light.x = pos;
        lightUpdatePosition(&light);
    }
    if (frameNm >= endFrame)
        delete this;
}
