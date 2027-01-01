// DoorSecret::msg_run (unit main/Container), on its own: the shared DoorSecret declaration has no msg_run.
#include "gameobject.h"
struct AnimationHeader;
struct _worldHeader;

extern int frameNm;
extern _worldHeader *world;
float evalHermite(float t, float p0, float p1, float m0, float m1);
void objectRemoveFromRunList(GameObject *o);
void worldSetDoorCollision(_worldHeader *w, int id, int v);
void worldMoveDoor(_worldHeader *w, int id, Point3 p, short a);

// Runs: slides open on a timer (sound at frame 0x78, eased move, collision off at 0xB5, removed at 0x12D).
void DoorSecret::msg_run()
{
    int t = frameNm - openFrame;
    if (t < 0x14)
        moveX++;
    if (t == 0x78)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_stnslid_open.anm"), this, 1.0f);
    if (t >= 0x79) {
        float f = (t - 0x78) * 0.016666666f;
        if (f > 1.0f)
            f = 1.0f;
        moveY = (int)(evalHermite(f, 0.0f, 1.0f, 0.0f, 1.5f) * 400.0f);
    }
    if (t >= 0xB5)
        worldSetDoorCollision(world, door, 0);
    if (t >= 0x12D)
        objectRemoveFromRunList(this);
    Point3 p;
    p.x = -(short)moveX * 0.25f;
    p.y = moveY * 0.25f;
    p.z = 0.0f;
    worldMoveDoor(world, door, p, 0);
}
