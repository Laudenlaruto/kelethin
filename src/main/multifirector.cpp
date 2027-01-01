// MultiFireProjectile::MultiFireProjectile (main/SkillMultiFire), on its own like firearrowctor.cpp.
#include "skillobjects.h"
#include "creature.h"
#include "particle.h"

// Flies at the speed the skill gives it along its heading, trailing a grey ribbon.
MultiFireProjectile::MultiFireProjectile(Point3 p, short h, GameObject *caster, int lvl, Skill *sk)
    : Projectile(p, caster, 0)
{
    heading = h;
    radius = 8.0f;
    skill = sk;
    level = lvl;
    float factor = (float)skill->evaluateRampAtRank(1, lvl, &owner);
    vel.x = icos(heading) * factor;
    vel.y = isin(heading) * factor;
    vel.z = 0;
    age = 0;
    done = 0;
    trail = P_StartTrail(1, 0x7A, 0.1499999911f, 0, 0x80, 0x80, 0x80, 0x20);
    P_ExtendTrail(trail, pos);
    objectAddToRunList(this);
}
