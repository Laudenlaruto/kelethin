// Creature::persue2 (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

inline float distance2(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

inline Point2 &operator*=(Point2 &v, float s)
{
    v.x *= s;
    v.y *= s;
    return v;
}

Point3 wallAndObjectSteering(Creature *c, float reach, float side, GameObject *ignore);

// Goes after `target`: round what stands in its way while it is far, straight when nothing is between them, else along the route.
void Creature::persue2(GameObject *target, float unused, float reach, float shootRadius)
{
    if (!target)
        return;
    short turn = 0;
    Point3 way(target->pos.x - pos.x, target->pos.y - pos.y, target->pos.z + 13.0f - (pos.z + 13.0f));
    float far = fabsf(sqrtf(dot(way, way)));
    if (!((frameNm ^ frameSlot) & 7))
        steer = wallAndObjectSteering(this, radius + 10.0f < far ? radius + 10.0f : far, radius + radius, target);
    if (steer.x != 0.0f && steer.y != 0.0f && far > reach + 5.0f) {
        Point3 to = steer;
        to.x += pos.x;
        to.y += pos.y;
        to.z += pos.z;
        turn = turnToFace(0, to);
    } else {
        Point3 from(pos.x, pos.y, pos.z + 13.0f);
        float t = worldHitscan(world, from, way, 1.1f, 3);
        if (t < 0.0f || t > 1.0f) {
            Point3 to = target->pos;
            turn = turnToFace(0, to);
        } else {
            for (int i = 0; i < 16; i++) {
                if (routeTarget.x == -1.0f || distance2(routeTarget, pos) < radius || routeRetryFrame < frameNm) {
                    routeRetryFrame = frameNm + 30;
                    getNextRoutePoint(&routeTarget, target->pos, reach, shootRadius, 0);
                    if (routeTarget.x == -1.0f)
                        break;
                } else {
                    break;
                }
            }
            if (routeTarget.x != -1.0f)
                turn = turnToFace(0, routeTarget);
            else
                turnToFace(0, target->pos);
        }
    }
    float speed = moveSpeed;
    if ((turn < 0 ? -turn : turn) > 16000) {
        speed *= 0.5f;
        vel *= 0.5f;
    }
    if (slowPct > 0 && slowPct <= 60)
        speed *= (60 - slowPct) * 0.016666666f;
    if (far > reach + 5.0f) {
        Point3 step(icos(heading) * speed, isin(heading) * speed, 0.0f);
        move2(step);
    }
}
