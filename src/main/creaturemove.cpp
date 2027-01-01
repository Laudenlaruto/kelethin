// Creature::move2 (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

extern "C" int sprintf(char *buf, const char *fmt, ...);
int worldPerturbWater(_worldHeader *w, Point3 at, float strength, float radius);
int worldCheckForWater(_worldHeader *w, Point3 at, float radius, float *height);
float worldFindStandHeight(_worldHeader *w, Point3 at, float radius);
int objectMoveWithWorldCollision(Point3 *pos, Point3 way, float radius, int kind, Point3 *hit);
void objectUpdateInGrid(GameObject *o);

// Moves the creature by `way` and its own velocity (units a second): it splashes in water, stops at walls, pushes itself out of what it runs into or
// stands on it, and falls. Returns 1 when it met a wall, 2 when it met an object and 4 when it came to the ground.
int Creature::move2(Point3 way)
{
    if (processing & 8)
        return 0;
    way.x += vel.x * 60.0f;
    way.y += vel.y * 60.0f;
    heading += turnRate;
    if (stateTimer)
        way = Point3(0.0f, 0.0f, 0.0f);
    vel2.x = way.x;
    vel2.y = way.y;
    vel = Point2(0.0f, 0.0f);
    turnRate = 0;
    if (flags64 & 0x100000) {
        quiet = 0;
    } else if (quiet) {
        int wet = 1;
        if (moveSpeed < 0.01f) {
            if (!(frameNm & 0xF))
                wet = worldPerturbWater(world, pos, 300.0f, 12.0f);
        } else {
            wet = worldPerturbWater(world, pos, 300.0f, 12.0f);
        }
        if (!wet)
            quiet = 0;
    } else if (!((frameNm ^ frameSlot) & 7)) {
        if (worldCheckForWater(world, pos, 12.0f, 0)) {
            quiet = 1;
            char name[64];
            eRand();
            sprintf(name, "foly_wtrsplash_sml%d.anm", 1);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 0.6f);
            worldPerturbWater(world, pos, 1500.0f, 24.0f);
        }
    }
    int met = 0;
    float stand = -100000.0f;
    Point3 hit;
    way *= 1.0f / 60.0f;
    if (way.x * way.x + way.y * way.y > 0.001f) {
        met = objectMoveWithWorldCollision(&pos, way, radius, 3, &hit) != 0;
        objectUpdateInGrid(this);
    }
    Point3 lo(pos.x - radius, pos.y - radius, pos.z - 1000.0f);
    Point3 hi(pos.x + radius, pos.y + radius, pos.z + 1000.0f);
    GameObject *found[16];
    objectFindInBox(lo, hi, found, 16);
    GameObject *touched[20];
    int n = 0;
    float head = pos.z + height;
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (o->flags & 1)
            continue;
        if (o == this)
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
            if (!(o->flags & 0x200) && !(flags & 0x401) && fabsf(far) > 0.001f) {
                float part = (radius + o->radius - far) / far;
                Point3 out(off.x * part, off.y * part, 0.0f);
                objectMoveWithWorldCollision(&pos, out, radius, 3, 0);
                objectUpdateInGrid(this);
            }
            o->msg_collision(this);
            met |= 2;
            touched[n++] = o;
        }
    }
    touched[n] = 0;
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
    if (met & 1)
        msg_collisionWorld(hit);
    if (met & 2)
        msg_moveCollision(touched);
    return met;
}
