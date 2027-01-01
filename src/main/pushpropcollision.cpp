// PushPhysicsProp::msg_collision (main/Prop), on its own.
#include "body.h"
#include "gameobject.h"
#include "player.h"
#include "vec.h"

inline int larger(int a, int b) { return a > b ? a : b; }

// A player who runs against it pushes it the way he goes, until it is fast enough, and all such blocks that it touches are pushed for 190 frames. Another
// block that is pushed longer hands that on to it.
void PushPhysicsProp::msg_collision(GameObject *other)
{
    if (other->flags & 0x40) {
        Player *player = (Player *)other;
        float len = 1.0f / sqrtf(player->walkVel.x * player->walkVel.x + player->walkVel.y * player->walkVel.y);
        Point3 dir(player->walkVel.x * len, player->walkVel.y * len, 0.0f);
        if (body.vel.x * dir.x + body.vel.y * dir.y < 1.0f) {
            body.vel.x += player->walkVel.x * 0.01f;
            body.vel.y += player->walkVel.y * 0.01f;
        }
        Point3 lo(pos.x - radius, pos.y - radius, -10000.0f);
        Point3 hi(pos.x + radius, pos.y + radius, 10000.0f);
        GameObject *found[16];
        objectFindInBox(lo, hi, found, 16);
        for (int i = 0; found[i]; i++) {
            GameObject *o = found[i];
            if (typeid(*o) == typeid(PushPhysicsProp))
                ((PushPhysicsProp *)o)->pushTime = 190;
        }
    }
    if (typeid(*other) == typeid(PushPhysicsProp)) {
        PushPhysicsProp *o = (PushPhysicsProp *)other;
        pushTime = larger(pushTime, o->pushTime);
    }
}
