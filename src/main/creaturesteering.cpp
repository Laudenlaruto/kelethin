// wallAndObjectSteering (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

// INFERRED (config/inferred.txt): the one scratch float `z` for both raises of from.z. Exact in the USA, Europe and Return to Arms builds, but so are other
// sources, and no build tells which it was. With a plain `from.z += 13.0f` 336 of 340 are right: at the second one (0x00108874..0x001088A8) retail has f1 and
// f0, ours f2 and f1, because local-alloc keeps from.z out of f0, where the first step of the minimum has just died. Also exact:
// - the variable shared with dir.x, dir.y, steer.x or steer.y instead;
// - a condition behind the minimum whose arm is dead (`if (nearest < 1.0f) reach *= nearest;`), or a check of two parts that nobody uses;
// - a value read before the test of steerSide and stored back unchanged in front of `from = c->pos`.
// `z` is taken because it adds no statement whose effect retail does not have.
float worldHitscanWithObjects(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who, GameObject **hit, int a, int b);

inline float nearer(float a, float b) { return b < a ? b : a; }

// Probes ahead and to both sides of the creature; when something is in the way it picks a side to slide
// round (remembered in steerSide) and returns the velocity that does it, zero otherwise. `ignore` is
// an object whose blocking does not count (the one being chased).
Point3 wallAndObjectSteering(Creature *c, float reach, float side, GameObject *ignore)
{
    Point3 steer;
    steer.x = 0.0f;
    steer.y = 0.0f;
    steer.z = 0.0f;
    GameObject *hits[5];
    hits[0] = 0;
    hits[1] = 0;
    hits[2] = 0;
    hits[3] = 0;
    hits[4] = 0;
    Point3 dir, from;
    float z;
    dir.x = icos(c->heading) * reach;
    dir.y = isin(c->heading) * reach;
    dir.z = c->radius;
    from = c->pos;
    z = from.z;
    z += 13.0f;
    from.z = z;
    float front = worldHitscanWithObjects(world, from, dir, 1.0f, c, &hits[0], 3, 1);
    if (front < 0.0f)
        front = 1.0f;
    from.x = c->pos.x + icos(c->heading + 0x4000) * c->radius;
    from.y = c->pos.y + isin(c->heading + 0x4000) * c->radius;
    from.z = c->pos.z + 13.0f;
    float left = worldHitscanWithObjects(world, from, dir, 1.0f, c, &hits[1], 3, 1);
    if (left < 0.0f)
        left = 1.0f;
    from.x = c->pos.x + icos(c->heading - 0x4000) * c->radius;
    from.y = c->pos.y + isin(c->heading - 0x4000) * c->radius;
    from.z = c->pos.z + 13.0f;
    float right = worldHitscanWithObjects(world, from, dir, 1.0f, c, &hits[2], 3, 1);
    if (right < 0.0f)
        right = 1.0f;
    if (front < 1.0f || left < 1.0f || right < 1.0f) {
        if (c->steerSide == 0) {
            from = c->pos;
            float nearest = nearer(nearer(front, left), right);
            z = from.z;
            z += 13.0f;
            from.z = z;
            dir.x = icos(c->heading + 0x4000) * (c->radius + 5.0f);
            dir.y = isin(c->heading + 0x4000) * (c->radius + 5.0f);
            dir.z = c->radius;
            float sideL = worldHitscanWithObjects(world, from, dir, 1.0f, c, &hits[3], 3, 1);
            if (sideL < 0.0f)
                sideL = 1.0f;
            dir.x = icos(c->heading - 0x4000) * (c->radius + 5.0f);
            dir.y = isin(c->heading - 0x4000) * (c->radius + 5.0f);
            dir.z = c->radius;
            float sideR = worldHitscanWithObjects(world, from, dir, 1.0f, c, &hits[4], 3, 1);
            if (sideR < 0.0f)
                sideR = 1.0f;
            if (ignore && ((hits[0] == ignore && front == nearest) || (hits[1] == ignore && left == nearest) ||
                           (hits[2] == ignore && right == nearest))) {
                // the way is only barred by the one it is after: it goes on
            } else if (hits[3] == ignore && sideL < nearest) {
                c->steerSide = 2;
            } else if (hits[4] == ignore && sideR < nearest) {
                c->steerSide = 1;
            } else if ((front < 1.0f || right < 1.0f || left < 1.0f) && sideR < 1.0f) {
                c->steerSide = 2;
            } else if ((front < 1.0f || right < 1.0f || left < 1.0f) && sideL < 1.0f) {
                c->steerSide = 1;
            } else {
                if (right < 1.0f)
                    c->steerSide = 2;
                else
                    c->steerSide = 1;
            }
        }
        if (c->steerSide == 1) {
            steer.x = icos(c->heading - 0x2EE0) * c->radius * 2.0f;
            steer.y = isin(c->heading - 0x2EE0) * c->radius * 2.0f;
        } else if (c->steerSide == 2) {
            steer.x = icos(c->heading + 0x2EE0) * c->radius * 2.0f;
            steer.y = isin(c->heading + 0x2EE0) * c->radius * 2.0f;
        }
    } else {
        c->steerSide = 0;
    }
    return steer;
}
