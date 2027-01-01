// Cyclops::Cyclops (main/Cyclops), on its own with the few declarations it needs: in cyclops.cpp its code changed with new
// names in gameobject.h and creature.h, which kept members of unrelated classes out of them.

#include "monsters.h"

extern int frameNm;
extern GameObject::resourceMap cyclopsResourceMap[][27];
void objectAddToSlowRunList(GameObject *o);
long long modelGetActiveChunks(_modelHeader *m, int set);
void animInitState(AnimationState *a);
void animAdd(AnimationState *a, AnimationHeader *h, int mode);

Cyclops::Cyclops(Point3 pos, short h, char **tags, int kind)
    : Creature(pos, h, cyclopsResourceMap[kind], (float)(int)(eRand() % 14 + 4), tags)
{
    c28 = 0x37;
    turnSpeed = 1.2f;
    radius = 35.0f;
    createdFrame = frameNm;
    flags64 |= 0x8801LL << 18;
    moveSpeed = 0;
    active = 0;
    state = 0;
    f3C0 = 0;
    setParameters(7.2f, 1.3f, 5.4f, 1.0f, 1.0f, 1);
    chunkSet = 0;
    int r = eRand();
    if (r & 1)
        chunkSet |= 1;
    if (r & 2)
        chunkSet |= 2;
    if (r & 4)
        chunkSet |= 4;
    if (r & 8)
        chunkSet |= 8;
    if (r & 0x10)
        chunkSet |= 0x10;
    else
        chunkSet |= 0x20;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[13].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.5f, 1, 1.5f, 2, 2.5f, 4, 0.0f, 0);
    setAnimEventFlags(5, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.6f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(9, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x10, 0.2f, 4, 0.8f, 8, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x12, 3.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}
