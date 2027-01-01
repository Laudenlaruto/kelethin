// ExplodeArrowProjectile::ExplodeArrowProjectile (main/ExplodeArrowProjectile), on its own.
#include "skillobjects.h"
#include "gameobject.h"

void objectAddToRunList(GameObject *o);
void *lumpFindResource(char *, char *);

class Skill;

// Flies at the speed the skill gives it along its heading (a plain launch sound at the start).
ExplodeArrowProjectile::ExplodeArrowProjectile(Point3 at, short h, GameObject *caster, int lvl, Skill *sk)
    : Projectile(at, caster, 0)
{
    skill = (Skill *)sk;
    heading = h;
    radius = 8.0f;
    level = lvl;
    float factor = (float)skill->evaluateRampAtRank(1, level, (GameObject *)owner.first->object);
    vel.x = icos(heading) * factor;
    vel.y = isin(heading) * factor;
    vel.z = 0;
    age = 0;
    done = 0;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_explarrow.anm"), this, 1.0f);
}
