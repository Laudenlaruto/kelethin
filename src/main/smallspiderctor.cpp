// SmallSpider's constructor (main/Spider), on its own.
#include "monsters.h"
#include "web.h"
#include "gameobject.h"

extern "C" char *strstr(const char *a, const char *b);
int strticmp(const char *a, const char *b);
void animRandomizeTime(AnimationState *a);
void objectAddToSlowRunList(GameObject *o);
extern GameObject::resourceMap smallSpiderResourceMap[];

// The radius and the speed are set twice: 10 and 50, then 5 and 50. Retail keeps no store of the first ones; the European build (SLES_523.25, 0x213650
// and 0x213658) does, because the read of frameNm stands between there. This order of the lines gives both retail and the European build.
SmallSpider::SmallSpider(Point3 pos, short h, char **tags) : Creature(pos, h, smallSpiderResourceMap, 1.0f, tags)
{
    heading = h;
    moveSpeed = 50.0f;
    turnSpeed = 0.7f;
    radius = 10.0f;
    active = 0;
    state = 0;
    createdFrame = frameNm;
    radius = 5.0f;
    speedScale = 0.2f;
    species = 0x12;
    moveSpeed = 50.0f;
    flags64 |= 0x8004001000LL;
    resist[2] = 1.0f;
    setParameters(0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 1);
    animAdd(&animation, (AnimationHeader *)resources[7].anim, 1);
    animRandomizeTime(&animation);
    state = 0;
    objectAddToSlowRunList(this);
    finishConstruction();
}
