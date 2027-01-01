// Root's constructor (unit main/Chest), on its own with the few declarations it needs.
#include "gameobject.h"
#include "light.h"
#include "particle.h"
#include "vec.h"

void objectAddToRunList(GameObject *o);

// The spell Root cast by `owner` at `at`: the nearest creature (flag 0x20, not 0x8 or 0x40, not rooted already) within 360 units, one in
// front of the owner before one behind him. The root holds it for `secs` seconds and draws a trail; with nobody near it goes away at once.
Root::Root(Point3 at, int unused, Creature *owner, float secs, _vagHeader *snd) : Projectile(at, 0, 0)
{
    float nearAhead = 10000000.0f;
    float nearBehind = 10000000.0f;
    int ahead = -1;
    int behind = -1;
    secs *= 60.0f;
    flags |= 0x4001;
    endFrame = (int)(frameNm + secs);
    objectAddToRunList(this);
    Point3 lo(pos.x - 360.0f, pos.y - 360.0f, pos.z - 360.0f);
    Point3 hi(pos.x + 360.0f, pos.y + 360.0f, pos.z + 360.0f);
    GameObject *found[32];
    objectFindInBox(lo, hi, found, 32);
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (o != this && o != owner && (o->flags & 0x20)) {
            float d = sqrtf(distSq(&o->pos, &pos));
            if (d < nearAhead || d < nearBehind) {
                if (!(o->flags & 8)) {
                    if (!(o->flags & 0x40)) {
                        if ((float)((Creature *)o)->timers[7] > 0.0f)
                            continue;
                        Point3 facing(icos(owner->heading), isin(owner->heading), 0.0f);
                        Point3 rel(o->pos.x - owner->pos.x, o->pos.y - owner->pos.y, 0.0f);
                        if (dot(facing, rel) > 0.0f) {
                            nearAhead = d;
                            ahead = i;
                        } else {
                            nearBehind = d;
                            behind = i;
                        }
                    }
                }
            }
        }
    }
    if (ahead != -1) {
        target = found[ahead];
    } else if (behind != ahead) {
        target = found[behind];
    } else {
        target = 0;
        delete this;
        return;
    }
    startFrame = frameNm;
    ((Creature *)target)->timers[7] = (int)secs;
    ((Creature *)target)->glowFrame = frameNm;
    heading = target->heading;
    pos = target->pos;
    trail = P_StartTrail(5, 0x1C6, 2.0f, 4, 0x80, 0x80, 0x80, 0x80);
    P_ExtendTrail(trail, pos);
    fBC = 1;
}
