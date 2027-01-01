// ShockOfFrost::ShockOfFrost (unit main/SkillShockOfFrost), on its own.
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "light.h"

float icos(int a);
float isin(int a);
void objectAddToRunList(GameObject *o);
extern int frameNm;

#include "skillobjects.h"

#include "lightset.h"

// A frost bolt with a blue light that flies along its heading at 350 a second for two seconds.
ShockOfFrost::ShockOfFrost(Point3 at, short h, int r, GameObject *caster, Skill *sk) : Projectile(at, caster, 0),
      light(at, 0, 128, 255, 150, 105.0f, 0.800999f)
{
    if (caster)
        listOnewayLink(&source, LINKS(caster), caster);
    rank = r;
    heading = h;
    vel = Point3(icos(heading) * 350.0f, isin(heading) * 350.0f, 0.0f);
    stop = frameNm + 120;
    skill = sk;
    hit = 0;
    last = 0;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_shockfrost.anm"), this, 1.0f);
}
