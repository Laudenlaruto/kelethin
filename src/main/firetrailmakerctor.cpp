// FireTrailMaker's constructor (unit main/Container), on its own: retail has FireTrail's constructor inlined in it (the
// trail it spawns right away), and an inline definition would drop the out-of-line copy from container.cpp.
#include "gameobject.h"

void objectUpdateInGrid(GameObject *o);
void objectAddToRunList(GameObject *o);

inline FireTrail::FireTrail(Point3 pos, Point3 dir, int kind, GameObject *owner, float seconds) : GameObject(pos, 0, 0)
{
    flags |= 0x421A;
    if (owner)
        listOnewayLink(&this->owner, LINKS(owner), owner);
    radius = 12.0f;
    height = 12.0f;
    if (this->owner.first && (((GameObject *)this->owner.first->object)->flags & 0x40)) {
        flags |= 0x800;
        objectUpdateInGrid(this);
        radius = 28.0f;
    }
    otherEnd = dir;
    this->kind = kind;
    endFrame = frameNm + (int)(seconds * 60.0f);
    objectAddToRunList(this);
}

FireTrailMaker::FireTrailMaker(Point3 pos, short h, GameObject *a, GameObject *b, float secs, float p2, float p3,
                               short s1, short s2, float p4)
    : GameObject(pos, 0, 0)
{
    flags |= 0x480B;
    objectUpdateInGrid(this);
    heading = h;
    if (a)
        listOnewayLink(&f58, LINKS(a), a);
    if (b)
        listOnewayLink(&f5C, LINKS(b), b);
    f66 = s2;
    f68 = p4;
    f62 = s1;
    f64 = (int)(p2 * 65536.0f * 0.016666666f);
    f60 = (int)(p3 * 65536.0f * 0.016666666f);
    f50 = (int)(frameNm + secs * 60.0f);
    objectAddToRunList(this);
    FireTrail *t = new (blockAlloc(sizeof(FireTrail))) FireTrail(this->pos, this->pos, f58.first != 0, b, f68);
    if (t)
        listOnewayLink(&f6C, LINKS(t), t);
}

float icos(int a);
float isin(int a);
// Steers toward the first object of f58 (at most 0x111 per frame, else heading += f64), moves along
// the wobbling heading, drops a FireTrail every few frames and deletes itself at its end frame.
void FireTrailMaker::msg_run()
{
    f54++;
    if (f58.first) {
        GameObject *t = (GameObject *)f58.first->object;
        short d = (short)(iatan2(t->pos.y - pos.y, t->pos.x - pos.x) - heading);
        int a = d < 0 ? -d : d;
        if (a >= 0x111) {
            if (d < 0)
                heading = heading - 0x111;
            else
                heading = heading + 0x111;
        } else {
            heading = heading + d;
        }
    } else {
        heading = heading + f64;
    }
    GameObject *owner = 0;
    if (f5C.first)
        owner = (GameObject *)f5C.first->object;
    float step = 0.016666666f;
    short wob = (short)(icos(f66 + f54 * f60) * (float)f62);
    pos.x = pos.x + icos((short)heading + wob) * 300.0f * step;
    pos.y = pos.y + isin((short)heading + wob) * 300.0f * step;
    if (f6C.first)
        ((FireTrail *)f6C.first->object)->otherEnd = pos;
    int every = 6;
    if (owner)
        every = (owner->flags & 0x40) ? 3 : 6;
    int n = f4C++;
    if (every < n) {
        f4C = 0;
        listDestroy(&f6C);
        FireTrail *t = new (blockAlloc(sizeof(FireTrail))) FireTrail(pos, pos, f58.first != 0, owner, f68);
        if (t)
            listOnewayLink(&f6C, LINKS(t), t);
    }
    if (frameNm >= f50)
        delete this;
}
