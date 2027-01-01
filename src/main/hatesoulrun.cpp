// HateSoul::msg_run (main/Innoruuk), on its own.
#define HATESOUL_RUN            // its declaration in innoruuk.h
#include "gameobject.h"
#include "creature.h"
#include "innoruuk.h"
#include "light.h"
#include "vec.h"

void P_SetTrailWidth(int id, int width);
void P_ExtendTrail(int id, Point3 at);

inline void normalize(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

inline void add(Point3 *sum, const Point3 &a, const Point3 &b)
{
    sum->x = a.x + b.x;
    sum->y = a.y + b.y;
    sum->z = a.z + b.z;
}

// Flies off with a trail that widens in the first quarter of a second, then turns a little every frame (turnsBack is which way); it lasts ten seconds.
void HateSoul::msg_run()
{
    int age = frameNm - startFrame;
    if (age < 15) {
        P_SetTrailWidth(trail, (int)(age * 0.06666667f * 700.0f + 35.0f));
        dir = Point3(icos(heading) * 540.0f, isin(heading) * 540.0f, 50.0f);
    } else if (turnsBack == 0) {
        heading += eRand() % 500 + 500;
        dir = Point3(icos(heading) * 540.0f, isin(heading) * 540.0f, 50.0f);
    } else {
        heading -= (int)(eRand() % 500) + 500;
        dir = Point3(icos(heading) * 540.0f, isin(heading) * 540.0f, 50.0f);
    }
    float r = 0.754f;
    int spin = 0x1AE0;
    move(dir);
    Point3 at;
    Point3 side(dir.y, -dir.x, 0.0f);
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
    if (frameNm - startFrame > 600)
        delete this;
}
