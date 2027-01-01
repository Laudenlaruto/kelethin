// ColdArrowProjectile::ColdArrowProjectile (main/ColdArrowProjectile), on its own like firearrowctor.cpp.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "light.h"

void objectAddToRunList(GameObject *o);
void *lumpFindResource(char *, char *);

#include "lightset.h"

ColdArrowProjectile::ColdArrowProjectile(Point3 p, short h, GameObject *caster, int lvl, Skill *sk)
    : Projectile(p, caster, 0),
      light(p, 89, 89, 130, 0, 156.0f, 0.0f)
{
    skill = (Skill *)sk;
    heading = h;
    radius = 7.0f;
    level = lvl;
    float factor = (float)skill->evaluateRampAtRank(1, level);
    vel.x = icos(heading) * factor;
    vel.y = isin(heading) * factor;
    vel.z = 0.0f;
    age = 0;
    done = 0;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_coldarrow.anm"), this, 1.0f);
}

// The particles of the unit.
#include "particle.h"
ParticleDef coldSmoke(65, 65, 144, 64, 28, 39, 49, 0, 23.0f, 72.2f, -5.5f, 1, 1, 6, 0);
ParticleDef coldSpeck(77, 89, 115, 129, 88, 74, 115, 128, 6.0f, 2.2f, -5.1f, 3, 0, 5, 0);
ParticleDef pack(111, 119, 215, 128, 76, 86, 210, 50, 5.0f, 0.05f, -0.1f, 3, 0, 4, 0);
