// FrostShard::FrostShard (unit main/SkillShockOfFrost), on its own.
#define FROSTSHARD_CTOR
#include "gameobject.h"
#include "creature.h"
#include "list.h"

float icos(int a);
float isin(int a);
void objectAddToRunList(GameObject *o);
extern int frameNm;

#include "frostshard.h"
// A shard that flies along its heading at 350 a second for a second.
FrostShard::FrostShard(Point3 at, short h, int r, GameObject *caster, Skill *sk, GameObject *tg)
    : Projectile(at, caster, 0)
{
    if (caster)
        listOnewayLink(&source, LINKS(caster), caster);
    rank = r;
    heading = h;
    vel = Point3(icos(heading) * 350.0f, isin(heading) * 350.0f, 0.0f);
    stop = frameNm + 60;
    skill = sk;
    target = tg;
    hit = 0;
    objectAddToRunList(this);
}
