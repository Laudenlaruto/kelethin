// PushPhysicsProp::msg_run (main/Prop), on its own.
#include "body.h"
#include "gameobject.h"
#include "objectlists.h"
#include "vec.h"

// The way from `b` to `a` on the ground.
inline void flatWay(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = a.x - b.x;
    way->y = a.y - b.y;
    way->z = 0.0f;
}

// Lets the body come to rest when it hardly moves.
#define CALM_BODY \
    if (fabsf(body.vel.x) + fabsf(body.vel.y) < 0.094f) { \
        body.vel.x = 0.0f; \
        body.vel.y = 0.0f; \
    } \
    if (fabsf(body.angMom.x) + fabsf(body.angMom.y) + fabsf(body.angMom.z) < 0.149f) { \
        body.angMom.x = 0.0f; \
        body.angMom.y = 0.0f; \
        body.angMom.z = 0.0f; \
    }

// While it is pushed: the block falls, stands on its eight corners, slides along walls and off whatever stands in its way. One that tips over the place
// where it last lay is stuck for half a second.
void PushPhysicsProp::msg_run()
{
    if (!pushTime)
        return;
    pushTime--;
    body.vel.z -= 0.17999997f / body.invMass;
    Point3 force(0.0f, 0.0f, 0.0f);
    Point3 torque(0.0f, 0.0f, 0.0f);
    if (tipTime)
        tipTime--;
    int tipped = 0;
    for (int i = 0; i < 8; i++) {
        Point3 corner(halfSize, halfSize, halfSize);
        if (i & 1)
            corner.x = -corner.x;
        if (i & 2)
            corner.y = -corner.y;
        if (i & 4)
            corner.z = -corner.z;
        matUntransform(&corner, &body.orient, &corner);
        corner += body.pos;
        float floor = floorHeight;
        float dx = corner.x - supportPos.x;
        float dy = corner.y - supportPos.y;
        float size = halfSize * 2.0f;
        if (dx * dx + dy * dy > size * size) {
            tipTime = 30;
            floor = 0.0f;
            tipped = 1;
        }
        if (corner.z < floor) {
            float depth = floor - corner.z;
            Point3 up(0.0f, 0.0f, 1.0f);
            Point3 vel;
            bodyGetVelocity(&body, &corner, &vel);
            float rise = vel.z;
            Point3 drag(-(vel.x * 0.1f), -(vel.y * 0.1f), 0.0f);
            bodyAddForce(&body, &corner, &drag, &force, &torque);
            if (rise < 0.0f) {
                bodyApplyImpulse(&body, corner, up, -0.2f);
                bodyGetVelocity(&body, &corner, &vel);
                rise = vel.z;
            }
            if (depth > 4.0f)
                depth = 4.0f;
            float lift = depth * 0.01f - rise * 0.01f;
            if (lift > 0.0f) {
                Point3 push;
                Point3 straight(0.0f, 0.0f, 1.0f);
                scaleTo(&push, &straight, lift);
                bodyAddForce(&body, &corner, &push, &force, &torque);
            }
        }
    }
    if (tipped) {
        if (!fF4)
            fF4 = 60;
        Point3 dir;
        flatWay(&dir, pos, supportPos);
        dir *= 1.0f / sqrtf(dot(dir, dir));
        if (body.vel.x * dir.x + body.vel.y * dir.y < 2.0f) {
            body.vel.x += dir.x * 0.05f;
            body.vel.y += dir.y * 0.05f;
        }
    }
    CALM_BODY
    bodyApplyForce(&body, force, torque, 1.0f);
    CALM_BODY
    pos = body.pos;
    pos.z -= halfSize;
    Point3 way(body.vel.x * body.invMass, body.vel.y * body.invMass, 0.0f);
    if (way.x * way.x + way.y * way.y > 0.001f) {
        Point3 normal;
        float part = worldClipMotion(world, pos, way, radius, 1, &normal);
        way *= part;
        pos += way;
        objectUpdateInGrid(this);
        if (part < 1.0f) {
            float into = 0.001f - (normal.x * body.vel.x + normal.y * body.vel.y);
            if (into > 0.0f) {
                body.vel.x += normal.x * into * 1.5f;
                body.vel.y += normal.y * into * 1.5f;
            }
        }
    }
    supportPos = pos;
    Point3 lo(pos.x - radius, pos.y - radius, pos.z);
    Point3 hi(pos.x + radius, pos.y + radius, pos.z + height - 6.0f);
    GameObject *found[16];
    float stand = -100000.0f;
    objectFindInBox(lo, hi, found, 16);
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
            if (o->flags & 0x10) {
                if (head < o->pos.z)
                    continue;
                float top = o->pos.z + o->height;
                if (top < pos.z)
                    continue;
                if (top - pos.z < 6.0f) {
                    if (top > stand)
                        stand = top;
                    supportPos = o->pos;
                    continue;
                }
            }
            float part = (radius + o->radius - far) / far;
            Point3 out(off.x * part, off.y * part, 0.0f);
            int stuck = tipTime;
            if (typeid(*o) == typeid(PushPhysicsProp) && ((PushPhysicsProp *)o)->tipTime)
                stuck = 1;
            if (!stuck) {
                out *= worldClipMotion(world, pos, out, radius, 1, 0);
                pos += out;
                objectUpdateInGrid(this);
            }
            off.x /= far;
            off.y /= far;
            float into = 0.001f - (off.x * body.vel.x + off.y * body.vel.y);
            if (into > 0.0f) {
                body.vel.x += off.x * into * 1.5f;
                body.vel.y += off.y * into * 1.5f;
            }
            objectUpdateInGrid(this);
            o->msg_collision(this);
            msg_collision(o);
        }
    }
    body.pos.x = pos.x;
    body.pos.y = pos.y;
    body.pos.z += body.vel.z * body.invMass;
    float ground = worldFindStandHeight(world, pos, radius);
    if (ground < stand)
        ground = stand;
    floorHeight = ground;
    if (pos.z - 0.01f <= ground && body.vel.z <= 0.0f)
        pos.z = ground;
    objectUpdateInGrid(this);
    if (fF4)
        fF4--;
}
