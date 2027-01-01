// PoisonArrowProjectile::PoisonArrowProjectile (main/SkillPoisonArrow), on its own like firearrowctor.cpp.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "light.h"

void objectAddToRunList(GameObject *o);
void *lumpFindResource(char *, char *);

#include "lightset.h"

PoisonArrowProjectile::PoisonArrowProjectile(Point3 p, short h, GameObject *caster, int lvl, Skill *sk)
    : Projectile(p, caster, 0),
      light(p, 60, 132, 68, 0, 120.0f, 0.0f)
{
    skill = (Skill *)sk;
    heading = h;
    radius = 5.0f;
    level = lvl;
    float factor = (float)skill->evaluateRampAtRank(1, lvl);
    vel.x = icos(heading) * factor;
    vel.y = isin(heading) * factor;
    vel.z = 0.0f;
    age = 0;
    done = 0;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_poisarrow.anm"), this, 1.0f);
}
