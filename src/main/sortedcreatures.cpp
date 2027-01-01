// objectGetSortedCreatureList (main/Prop), on its own.
#include "gameobject.h"
#include "list.h"
#include "vec.h"

float distanceToPlane2(Point3 *a, Point2 *n, Point3 *p);

inline void setPoint(Point3 *p, float x, float y, float z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}

inline int nearestInt(float v) { return (int)(v >= 0.0f ? v + 0.5f : v - 0.5f); }

inline float flatSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

// Puts the living creatures round `pos` into `out`, the nearest first: those in front of `heading`, within `arc` degrees if it is not -1, and only the
// enemies of `who` if he is given.
void objectGetSortedCreatureList(Point3 pos, short heading, float radius, float arc, ListHead *out, Creature *who)
{
    Point3 lo, hi;
    Point2 front;
    Point2 left(0.0f, 0.0f);
    Point2 right(0.0f, 0.0f);
    GameObject *found[512];
    setPoint(&lo, pos.x - radius, pos.y - radius, pos.z - radius);
    setPoint(&hi, pos.x + radius, pos.y + radius, pos.z + radius);
    objectFindInBox(lo, hi, found, 512);
    front.x = icos(heading);
    front.y = isin(heading);
    if (arc != -1.0f) {
        short dir = heading + nearestInt(arc * 0.5f * 182.04444f) - 0x4000;
        left.x = icos(dir);
        left.y = isin(dir);
        dir = heading - nearestInt(arc * 0.5f * 182.04444f) + 0x4000;
        right.x = icos(dir);
        right.y = isin(dir);
    }
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (!(o->flags & 0x20))
            continue;
        if (o->flags & 0xD)
            continue;
        if (who && !who->isEnemy(o))
            continue;
        if (arc != -1.0f) {
            if (distanceToPlane2(&pos, &left, &o->pos) < 0.0f)
                continue;
            if (distanceToPlane2(&pos, &right, &o->pos) < 0.0f)
                continue;
        }
        if (distanceToPlane2(&pos, &front, &o->pos) > 0.0f) {
            float far = flatSq(pos, o->pos);
            int done = 0;
            for (ListNode *n = out->first; n; n = n->next) {
                if (flatSq(pos, ((GameObject *)n->object)->pos) <= far) {
                    listInsert(out, n, o);
                    done = 1;
                    break;
                }
            }
            if (!done)
                listInsert(out, 0, o);
        }
    }
}
