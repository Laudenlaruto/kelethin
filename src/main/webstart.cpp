// Web::start (at a creature) (main/Web), on its own.
#include "webstrand.h"
#include "gameobject.h"
#include "creature.h"
#include "net.h"
#include "player.h"
#include "list.h"
#include "vec.h"

inline void normalize(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

// Thrown from `a` at a creature, a little above its feet.
void Web::start(Point3 a, Creature *at, float speed, int delay)
{
    if (target.first) {
        listDestroy(&target);
        target.first = 0;
    }
    listOnewayLink(&target, LINKS(at), at);
    Point3 to = at->pos;
    to.z += at->height * 0.25f;
    Point3 way = to - a;
    normalize(way);
    way *= speed;
    start(a, way, delay);
}
