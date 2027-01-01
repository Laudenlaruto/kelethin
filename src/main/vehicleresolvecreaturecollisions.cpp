// Vehicle::resolveCreatureCollisions (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "player.h"
#include "vec.h"
#include "vecptr.h"

void objectUpdateInGrid(GameObject *o);
int objectMoveWithWorldCollision(Point3 *pos, Point3 delta, float radius, int mode, Point3 *hit);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
extern int objectIgnoreFlags;
extern int frameNm;

#include "container.h"

static inline void findTouching(GameObject *o, GameObject **out, int max)
{
    objectFindInBox(Point3(o->pos.x - o->radius, o->pos.y - o->radius, o->pos.z - o->radius),
                    Point3(o->pos.x + o->radius, o->pos.y + o->radius, o->pos.z + o->radius), out, max);
}

static inline void normalizeXY(Point3 *v)
{
    float inv = 1.0f / sqrtf(v->x * v->x + v->y * v->y);
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

// The same; the length before.
static inline float normalizeXYLen(Point3 *v)
{
    float len = sqrtf(v->x * v->x + v->y * v->y);
    float inv = 1.0f / len;
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
    return len;
}

// Keeps the body spheres on the body, then pushes every creature that overlaps one of them out of the way and hurts the ones the
// vehicle runs into at speed.
void Vehicle::resolveCreatureCollisions()
{
    GameObject *found[64];
    int i;
    ListNode *n;
    GameObject *o;
    for (i = 0; i < sphereCount; i++) {
        VehicleBodySphere *s = spheres[i];
        if (s) {
            s->pos.x = pos.x + orient.m[3] * s->along;
            s->pos.y = pos.y + orient.m[4] * s->along;
            s->pos.z = pos.z + orient.m[5] * s->along;
            objectUpdateInGrid(s);
        }
    }
    int saved = objectIgnoreFlags;
    objectIgnoreFlags = 1;
    for (i = 0; i < sphereCount; i++) {
        VehicleBodySphere *s = spheres[i];
        if (!s)
            continue;
        o = s;
        findTouching(o, found, 64);
        for (int j = 0; found[j]; j++) {
            if ((found[j]->flags & 0x40) && ((Player *)found[j])->vehicle)
                continue;
            if (found[j] == s)
                continue;
            int k;
            for (k = 0; k < sphereCount; k++)
                if (found[j] == spheres[k])
                    break;
            if (k != sphereCount)
                continue;
            Point3 d;
            float dx = found[j]->pos.x - s->pos.x;
            float dy = found[j]->pos.y - s->pos.y;
            d.x = dx;
            d.y = dy;
            float dist = sqrtf(d.x * d.x + d.y * d.y);
            if (dist + 0.001f < s->radius + found[j]->radius) {
                for (n = hitList.first; n; n = n->next)
                    if (n->object == found[j])
                        break;
                if (n)
                    continue;
                listOnewayLink(&hitList, LINKS(found[j]), found[j]);
                if (found[j]->flags & 0x200)
                    continue;
                if (__builtin_fabsf(dist) > 0.001f) {
                    float push = (s->radius + found[j]->radius - dist) / dist;
                    objectMoveWithWorldCollision(&found[j]->pos, Point3(d.x * push, d.y * push, 0.0f), s->radius, 1, 0);
                    objectUpdateInGrid(found[j]);
                }
            }
        }
    }
    objectIgnoreFlags = saved;
    Point3 dir;
    Point3 vel;
    for (n = hitList.first; n; n = n->next) {
        o = (GameObject *)n->object;
        dir.x = o->pos.x - pos.x;
        dir.y = o->pos.y - pos.y;
        dir.z = 0.0f;
        float zero = 0.0f;
        normalizeXY(&dir);
        vel = getParticleVelocity(&o->pos);
        vel.z = zero;
        float speed = normalizeXYLen(&vel);
        float along = dot(dir, vel);
        if (along > zero) {
            speed *= along;
            if (speed > 4.0f) {
                if (o->flags & 0x20) {
                    ((Creature *)o)->slideSpeed = (speed - 4.0f) * 1966.0f / (unsigned char)o->c28;
                    ((Creature *)o)->hurtDir = iatan2(dir.y, dir.x);
                }
                if (!(o->flags & 0x40) && !(frameNm & 7))
                    o->msg_hurt((int)((speed - 4.0f) * 256.0f) / (unsigned char)o->c28, 0, 0);
            }
        }
    }
    listDestroy(&hitList);
}
