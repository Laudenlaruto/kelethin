// Spider's constructor (main/Spider), on its own.
#include "monsters.h"
#include "web.h"
#include "gameobject.h"

extern "C" char *strstr(const char *a, const char *b);
int strticmp(const char *a, const char *b);
void animRandomizeTime(AnimationState *a);
void objectAddToSlowRunList(GameObject *o);
extern char levelName[];        // (the short name of the level at 0x51)
extern GameObject::resourceMap spiderResourceMap[];

// The spider of the ice (kind 1) and of the tower (2) look different; which it is the name of the level says.
Spider::Spider(Point3 pos, short h, char **tags)
    : Creature(pos, h, spiderResourceMap, (float)(int)((eRand() & 7) + (eRand() & 7) + 0x20), tags)
{
    heading = h;
    moveSpeed = 80.0f;
    turnSpeed = 0.7f;
    radius = 48.0f;
    createdFrame = frameNm;
    active = 0;
    state = 0;
    setParameters(8.0f, 1.0f, 1.6f, 1.6f, 5.5f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[7].anim, 1);
    animRandomizeTime(&animation);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    objectAddToSlowRunList(this);
    resources[9].anim->events[0].time = 0.3f;
    resources[9].anim->events[0].flags = 2;
    resources[9].anim->events[1].time = 0.3f;
    resources[9].anim->events[1].flags = 1;
    resources[12].anim->events[0].time = 0.01f;
    resources[12].anim->events[0].flags = 1;
    resources[11].anim->events[0].time = 0.4f;
    resources[11].anim->events[0].flags = 4;
    resources[11].anim->events[1].time = 0.4f;
    resources[11].anim->events[1].flags = 1;
    if (strstr(levelName + 0x51, "ice")) {
        kind = 1;
        resist[1] = 1.0f;
        resist[2] = -1.0f;
    } else if (strstr(levelName + 0x51, "tower")) {
        kind = 2;
    }
}
