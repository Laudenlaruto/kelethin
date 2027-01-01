// Creature::flee2 (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

inline float distance2(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

Point3 wallAndObjectSteering(Creature *c, float reach, float side, GameObject *ignore);

// Runs away from `from`: to a place near its home, round what stands in its way, or along the route that leads away.
void Creature::flee2(GameObject *from)
{
    if (!from)
        return;
    if ((routeTarget.x == -1.0f && routeTarget.y == -1.0f) || distance2(routeTarget, pos) < radius)
        routeTarget = getSmartRandomDestination(300);
    else if (distanceSq(pos, home) > homeRadius * homeRadius - 400.0f)
        routeTarget = home;
    if (!((frameNm ^ frameSlot) & 7))
        steer = wallAndObjectSteering(this, radius + 10.0f, radius + radius, 0);
    if (steer.x != 0.0f && steer.y != 0.0f) {
        Point3 to = steer;
        to.x += pos.x;
        to.y += pos.y;
        to.z += pos.z;
        turnToFace(0, to);
    } else {
        Point3 next = getCurrentRoutePoint();
        for (int i = 0; i < 16; i++) {
            if (next.x == -1.0f || distance2(next, pos) < radius) {
                getNextRoutePoint(&next, from->pos, 0.0f, homeRadius, 1);
                if (next.x == -1.0f)
                    break;
            } else {
                break;
            }
        }
        if (next.x == -1.0f)
            next = routeTarget;
        turnToFace(0, next);
    }
    float speed = moveSpeed;
    if (slowPct > 0 && slowPct <= 60)
        speed *= (60 - slowPct) * 0.016666666f;
    Point3 step(icos(heading) * speed, isin(heading) * speed, 0.0f);
    move2(step);
}
