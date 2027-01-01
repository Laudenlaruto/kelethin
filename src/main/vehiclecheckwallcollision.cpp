// Vehicle::checkWallCollision (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"
#include "line.h"

static inline Point3 operator-(const Point3 &a) { return Point3(-a.x, -a.y, -a.z); }

int Vehicle::checkWallCollision()
{
    gameLineCollisionPacket hits[8];
    Point3 vel;
    Point3 at;
    Point3 normal;
    int n = 0;
    Point3 points[50];
    Point3 before;
    int side[50];
    int i;
    int k;

    before = this->vel;
    for (i = 0; i < 4; i++) {
        if (gameLineRayCollision(&floorBox[i], &pos, hits, 8)) {
            vel = getParticleVelocity(&floorBox[i]);
            normal = hits[0].point->normal;
            at = floorBox[i];
            Point3 d = floorBox[i] - pos;
            if (dot(normal, d) < 0.0f && impulse(&at, &normal, &vel, 0.15f, 0, 1))
                goto bounced;
        }
    }
    for (i = 0; i < 4; i++) {
        int next = i != 3 ? i + 1 : 0;
        int count = gameLineRayCollision(&floorBox[next], &floorBox[i], hits, 8);
        for (k = 0; k < count; k++) {
            points[n] = hits[k].point->pos;
            side[n] = i;
            n++;
            if (hits[k].line->closed || hits[k].point->index < hits[k].line->count - 1) {
                LinePoint *p = &hits[k].line->points[(hits[k].point->index + 1) % hits[k].line->count];
                points[n] = p->pos;
                side[n] = i;
                n++;
            }
        }
    }
    for (i = 0; i < n; i++) {
        for (k = 0; k < 4; k++)
            if (distanceToPlane(&floorBox[k], &topBox[k], &points[i]) > 0.0f)
                break;
        if (k == 4) {
            vel = getParticleVelocity(&points[i]);
            normal = -topBox[side[i]];
            at = points[i];
            if (impulse(&at, &normal, &vel, 0.15f, 0, 1))
                goto bounced;
        }
    }
    return 0;

bounced:
    if (hitTimer == 0) {
        eventCollisionWall(&before, &normal);
        hitTimer = 60;
    }
    return 1;
}
