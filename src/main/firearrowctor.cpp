// FireArrowProjectile::FireArrowProjectile (main/FireArrowProjectile), on its own like explodearrowctor.cpp.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "light.h"

void objectAddToRunList(GameObject *o);
void *lumpFindResource(char *, char *);

#include "lightset.h"

FireArrowProjectile::FireArrowProjectile(Point3 p, short h, GameObject *caster, int lvl, Skill *sk)
    : Projectile(p, caster, 0),
      light(p, 109, 100, 76, 0, 96.0f, 0.0f)
{
    skill = (Skill *)sk;
    heading = h;
    level = lvl;
    radius = skill->evaluateRampAtRank(2, lvl);
    float factor = (float)skill->evaluateRampAtRank(1, level);
    vel.x = icos(heading) * factor;
    vel.y = isin(heading) * factor;
    vel.z = 0.0f;
    age = 0;
    done = 0;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_firearrow.anm"), this, 1.0f);
}
