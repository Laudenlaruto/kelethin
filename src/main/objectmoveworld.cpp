// objectMoveWithWorldCollision and GameObject::genericMove (main/GameObject): genericMove must stand behind the other in one file, as in retail. When the
// compiler has seen the function it does not make a likely branch of 0x00141EF0, whose target leads to a call of it.
#include "gameobject.h"
#include "creature.h"
#include "objectlists.h"
#include "vec.h"

float worldClipMotion(_worldHeader *w, Point3 from, Point3 way, float radius, int kind, Point3 *normal);

// Moves *pos along `way` through the world and slides along what is in its way, eleven pieces at the most; `normal` is that of the last thing it met.
// Returns whether it met anything.
int objectMoveWithWorldCollision(Point3 *pos, Point3 way, float radius, int kind, Point3 *normal)
{
    int met = 0;
    int left = 10;
    float rest = 1.0f;
    Point3 at = *pos;
    Point3 n;
    do {
        Point3 step;
        scaleTo(&step, &way, rest);
        float t = worldClipMotion(world, at, step, radius, kind, &n);
        rest -= t;
        Point3 done = step * t;
        at += done;
        if (rest > 0.001f) {
            float into = 0.001f - dot(n, way);
            if (into > 0.0f) {
                Point3 off = n * into;
                way += off;
            }
            met = 1;
        }
        if (left-- == 0)
            break;
    } while (rest > 0.001f);
    *pos = at;
    if (normal)
        *normal = n;
    return met;
}

float worldFindStandHeight(_worldHeader *w, Point3 at, float radius);
extern ListHead objectGrid[120][120];
extern ListHead ghostObjectGrid[120][120];
extern ListHead offTheGrid_00486890;

// Puts the object into the list of the place in the grid where it stands now (as objectUpdateInGrid).
inline void updateInGrid(GameObject *o)
{
    ListNode *n = o->list08.first->partner;
    n->prev->next = n->next;
    if (n->next)
        n->next->prev = n->prev;
    int x = ((int)o->pos.x + 0x3C00) >> 8;
    int y = ((int)o->pos.y + 0x3C00) >> 8;
    ListHead *head;
    if (x >= 0 && x < 120 && y >= 0 && y < 120) {
        if (o->flags & 0x800)
            head = &ghostObjectGrid[y][x];
        else
            head = &objectGrid[y][x];
    } else {
        head = &offTheGrid_00486890;
    }
    n->next = head->first;
    n->prev = (ListNode *)head;
    head->first = n;
    if (n->next)
        n->next->prev = n;
}

// Moves the object by `way` (units a second): it stops at walls, is pushed out of what it runs into or stands on it, and falls. `other` is left out.
// Returns 1 when it met a wall, 2 when it was pushed out of an object and 4 when it came to the ground.
int GameObject::genericMove(Point3 way, GameObject *other)
{
    int met = 0;
    float stand = -100000.0f;
    way *= 1.0f / 60.0f;
    if (dot(way, way) > 0.001f) {
        int kind = 1;
        if (flags & 0x20)
            kind = 3;
        if (flags & 0x40)
            kind |= 4;
        met = objectMoveWithWorldCollision(&pos, way, radius, kind, 0) != 0;
        updateInGrid(this);
    }
    Point3 lo(pos.x - radius, pos.y - radius, pos.z - 1000.0f);
    Point3 hi(pos.x + radius, pos.y + radius, pos.z + 1000.0f);
    GameObject *found[64];
    objectFindInBox(lo, hi, found, 64);
    float head = pos.z + height;
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (o->flags & 1)
            continue;
        if (o == this)
            continue;
        if (o == other)
            continue;
        Point2 off(pos.x - o->pos.x, pos.y - o->pos.y);
        float far = sqrtf(off.x * off.x + off.y * off.y);
        if (far + 0.001f < radius + o->radius) {
            if ((o->flags | flags) & 0x10) {
                if (head < o->pos.z + 3.0f)
                    continue;
                float top = o->pos.z + o->height;
                if (top < pos.z)
                    continue;
                if (top - pos.z < 5.0f && !(o->flags & 0x200) && !(flags & 0x400)) {
                    if (top > stand)
                        stand = top;
                    continue;
                }
            }
            if (!(o->flags & 0x200) && !(flags & 0x400) && fabsf(far) > 0.001f) {
                float part = (radius + o->radius - far) / far;
                Point3 out(off.x * part, off.y * part, 0.0f);
                objectMoveWithWorldCollision(&pos, out, radius, 1, 0);
                updateInGrid(this);
                met |= 2;
            }
            if (!(flags & 0x20000))
                o->msg_collision(this);
            msg_collision(o);
        }
    }
    float ground = worldFindStandHeight(world, pos, radius);
    if (ground < stand)
        ground = stand;
    speedZ -= 8.9999991f;
    pos.z += speedZ * (1.0f / 60.0f);
    if (pos.z - 0.01f <= ground) {
        pos.z = ground;
        if (speedZ < 0.0f) {
            speedZ = 0.0f;
            met |= 4;
        }
    }
    return met;
}
