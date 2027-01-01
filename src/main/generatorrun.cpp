// Generator::msg_run (main/Generator), on its own.
#include "generator.h"
#include "list.h"
#include "vec.h"

float worldHitscanWithObjects(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who, GameObject **hit, int a, int b);
extern _worldHeader *world;

// Waits until a player crosses the line before it or (spawnFlags 2) comes near, unless it has a trigger (1); then it makes its creature, and another one whenever that is dead.
void Generator::msg_run()
{
    if (everyFrame(0))
        return;
    if (!objectActivationCheck(600))
        return;
    switch (state) {
    case 0:
        if (spawnFlags & 2) {
            Point3 way(icos(heading), isin(heading), 0.0f);
            Point3 from(pos.x, pos.y, pos.z + 10.0f);
            GameObject *hit;
            float t = worldHitscanWithObjects(world, from, way * 500.0f, 1.1f, this, &hit, 0, 0);
            if (t > 0.0f && t < 1.0f && hit && (hit->flags & 0x40)) {
                setState(3);
            } else if (((frameNm ^ frameSlot) & 7) == 0) {
                Point3 at = pos;
                at += Point3(icos(heading) * 200.0f, isin(heading) * 200.0f, 0.0f);
                GameObject *found[128];
                Point3 lo(at.x - 200.0f, at.y - 200.0f, at.z - 200.0f);
                Point3 hi(at.x + 200.0f, at.y + 200.0f, at.z + 200.0f);
                objectFindInBox(lo, hi, found, 128);
                for (int i = 0; found[i]; i++) {
                    if (!(found[i]->flags & 0x40))
                        continue;
                    if (found[i]->flags & 8)
                        continue;
                    setState(3);
                }
            }
        } else if (!(spawnFlags & 1)) {
            Point3 way(icos(heading), isin(heading), 0.0f);
            Point3 from(pos.x, pos.y, pos.z + 10.0f);
            GameObject *hit;
            float t = worldHitscanWithObjects(world, from, way * 500.0f, 1.1f, this, &hit, 0, 0);
            if (t > 0.0f && t < 1.0f && hit && (hit->flags & 0x40)) {
                setState(3);
            }
        }
        break;
    case 3:
        if (!spawned.first || (((GameObject *)spawned.first->object)->flags & 8)) {
            if (saved < f3CC) {
                listDestroy(&spawned);
                spawned.first = 0;
                GameObject *o = objectCreateByName(spawnName, pos, heading, 0);
                if (o && (o->flags & 0x20)) {
                    ((Creature *)o)->flags64 |= 0x1000000;
                    listOnewayLink(&spawned, LINKS(o), o);
                }
                saved++;
            }
        }
        break;
    case 10:
        break;
    }
}
