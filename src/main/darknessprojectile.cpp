// DarknessProjectile's constructor (unit main/SkillDarkness), on its own: SkillDarkness::cast in skilldarkness.cpp only needs the
// declaration. msg_run is in darknessprojectilerun.cpp.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "light.h"
#include "lightset.h"
#include "list.h"
#include "vec.h"

void objectAddToRunList(GameObject *o);

// It carries a light that takes light away: as dark as the place is bright.
DarknessProjectile::DarknessProjectile(Point3 at, Point3 dir, Skill *s, int r, GameObject *c)
    : GameObject(at, 0, 0), light(at, -126, -126, -126, 0, 168.0f, 0.0f)
{
    flags |= 0x4001;
    vel = dir * 0.016666666f;
    life = 108;
    skill = s;
    rank = r;
    settled = 0;
    flying = 1;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_engulf.anm"), c, 1.0f);
    if (c)
        listOnewayLink(&caster, &c->list00, c);
    short ambient[4];
    lightGetAmbient(ambient);
    light.colR = 1 - ambient[0];
    light.colG = 1 - ambient[1];
    light.colB = 1 - ambient[2];
    objectAddToRunList(this);
}
