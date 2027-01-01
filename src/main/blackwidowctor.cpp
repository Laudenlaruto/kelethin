// BlackWidow's constructor (main/BlackWidow), on its own.
#include "monsters.h"
#include "web.h"
#include "gameobject.h"

extern "C" char *strstr(const char *a, const char *b);
int strticmp(const char *a, const char *b);
void animRandomizeTime(AnimationState *a);
void objectAddToSlowRunList(GameObject *o);
extern GameObject::resourceMap blackWidowResourceMap[];

// The radius is set twice: 48, then its own 15. Retail keeps no store of the first one; the European build (SLES_523.25, 0x213b54) and the sequel do,
// because the read of frameNm stands between the two there. This order of the lines gives both retail and the European build.
// The widow; the one of the pit waits (state 16) until it is called.
BlackWidow::BlackWidow(Point3 pos, short h, char **tags, char *name)
    : Creature(pos, h, blackWidowResourceMap, (float)(int)((eRand() & 7) + (eRand() & 7) + 0x20), tags), web(0x23, 0xB4)
{
    heading = h;
    moveSpeed = 140.0f;
    turnSpeed = 0.7f;
    radius = 48.0f;
    active = 0;
    state = 0;
    createdFrame = frameNm;
    radius = 15.0f;
    speedScale = 0.5f;
    species = 0x12;
    flags64 |= 0x8000001000LL;
    resist[2] = 0.9f;
    f3CC = 0;
    f3C0 = 0;
    setParameters(1.0f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    animInitState(&animation);
    if (strticmp(name, "blackwidowpit") == 0) {
        animAdd(&animation, (AnimationHeader *)resources[18].anim, 4);
        flags |= 1;
        flags64 |= 0x01200800LL;
        state = 0x10;
    } else {
        animAdd(&animation, (AnimationHeader *)resources[14].anim, 1);
        animRandomizeTime(&animation);
        state = 0;
    }
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    objectAddToSlowRunList(this);
    setAnimEventFlags(0x10, 0.4f, 1, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(4, 0.5f, 2, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(6, 0.2f, 2, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(8, 0.3f, 4, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(9, 0.3f, 4, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(10, 0.3f, 4, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(11, 0.3f, 4, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(0x12, 2.3f, 1, 0, 0, 0, 0, 0, 0);
    finishConstruction();
}
