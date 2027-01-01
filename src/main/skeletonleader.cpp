// Skeleton::findLeader and Skeleton::followLeader (main/Skeleton), on their own.
#include "monsters.h"
#include "list.h"
#include "vec.h"

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float width);

inline float lengthSq(const Point3 &a) { return a.x * a.x + a.y * a.y + a.z * a.z; }

// Picks the nearest skeleton in front of it (within 120 units, not itself, without a leader, not circular) as its leader and
// links the two lists (0x3C4 of the leader, 0x3C0 of itself).
void Skeleton::findLeader()
{
    GameObject *found[32];
    Skeleton *leader = 0;
    float best = 120.0f;
    Point3 lo(pos.x - 200.0f, pos.y - 200.0f, pos.z - 200.0f);
    Point3 hi(pos.x + 200.0f, pos.y + 200.0f, pos.z + 200.0f);
    objectFindInBox(lo, hi, found, 32);
    for (int i = 0; found[i]; i++) {
        if (!(typeid(*found[i]) == typeid(Skeleton)))
            continue;
        if (found[i] == this)
            continue;
        if (((Skeleton *)found[i])->f3C4.first)
            continue;
        if (bIsCircular((Skeleton *)found[i], this))
            continue;
        Point3 d;
        d.x = found[i]->pos.x - pos.x;
        d.y = found[i]->pos.y - pos.y;
        d.z = (found[i]->pos.z + found[i]->height * 0.5f) - (pos.z + height * 0.5f);
        short a = 0x4000 - iatan2(d.x, d.y);
        if ((unsigned)(a - 1) >= 0x1FFF) {
            if (a >= 0)
                continue;
            if (a < -0x4E1F)
                continue;
        }
        float dist = dist2D(&pos, &found[i]->pos);
        if (dist < best) {
            leader = (Skeleton *)found[i];
            best = dist;
        }
    }
    if (leader) {
        listOnewayLink(&leader->f3C4, LINKS(this), this);
        listOnewayLink(&f3C0, LINKS(leader), leader);
    }
}

// Walks to a spot 48 units behind its leader (at its side when the leader is more than 0x1FFF off to one side), then
// turns towards a point 10 units ahead of the leader and steps towards the spot (50 units) when it is more than 2 away and
// nearer to it than to the leader; a blue debug line marks the spot behind.
void Skeleton::followLeader()
{
    Point3 move(0.0f, 0.0f, 0.0f);
    ListNode *node = f3C0.first;
    if (node) {
        Skeleton *leader = (Skeleton *)node->object;
        Point3 spot = leader->pos;
        Point3 d;
        d.x = leader->pos.x - pos.x;
        d.y = leader->pos.y - pos.y;
        d.z = (leader->pos.z + leader->height * 0.5f) - (pos.z + height * 0.5f);
        if ((short)(0x4000 - iatan2(d.x, d.y)) >= -0x1FFF) {
            spot.x += icos(leader->heading + 0x8000) * 48.0f;
            spot.y += isin(leader->heading + 0x8000) * 48.0f;
            P_Line(pos, spot, 0, 0, 255, 255, 0, 0, 255, 255, 0.0f);
        } else {
            spot.x += icos(leader->heading + 0x4000) * 48.0f;
            spot.y += isin(leader->heading + 0x4000) * 48.0f;
        }
        float toSpot = dist2D(&pos, &spot);
        float toLeader = dist2D(&pos, &leader->pos);
        if (2.0f < toSpot) {
            move = spot - pos;
            move *= 1.0f / sqrtf(lengthSq(move));
            move *= 50.0f;
        }
        turnToFace(0, Point3(pos.x + icos(leader->heading) * 10.0f, pos.y + isin(leader->heading) * 10.0f, pos.z));
        if (toSpot < toLeader)
            move2(move);
    } else {
        move2(move);
    }
}
