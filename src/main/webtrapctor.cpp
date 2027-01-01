// The two constructors of WebTrap (main/Web), on their own.
#define WEBTRAP_CTOR            // their declarations in gameobject.h
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

void objectAddToRunList(GameObject *o);
extern _worldHeader *world;

// A web between two points, for ten seconds.
WebTrap::WebTrap(Point3 a, Point3 b) : GameObject(a, 0, 0)
{
    f4C = 0;
    f54 = b;
    f84 = 0;
    c28 = -1;
    c29 = -1;
    f9C = 0.0f;
    f98 = 1;
    f50 = frameNm + 600;
    f84 = 50;
    flags |= 1;
    f88 = 0;
    f94 = 0;
    f6C = (pos + f54) * 0.5f;
    f78 = f6C;
    objectAddToRunList(this);
    f8C = (_texture *)lumpFindResource("fx.lmp", "spiderweb.tex");
    f90 = 0;
}

// One of the level's: from where it is to the wall across, and it stays.
WebTrap::WebTrap(Point3 at, short h, char **tags) : GameObject(at, 0, tags)
{
    f4C = 0;
    f88 = 0;
    Point3 from = at;
    from.z += 24.0f;
    Point3 way(isin(h), icos(h), 0.0f);
    way *= 500.0f;
    float t = worldHitscan(world, from, way, 1200.0f, 0);
    if (t > 0.0f && t <= 1.0f) {
        f54 += from + way * t;
        c28 = -1;
        c29 = -1;
        f9C = 0.0f;
        f98 = 1;
        f50 = -1;
        f84 = 50;
        flags |= 1;
        f94 = 0;
        f6C = (pos + f54) * 0.5f;
        f78 = f6C;
        f8C = (_texture *)lumpFindResource("fx.lmp", "spiderweb.tex");
        f90 = 0;
        objectAddToRunList(this);
    } else {
        objectAddToDeleteList(this);
    }
}
