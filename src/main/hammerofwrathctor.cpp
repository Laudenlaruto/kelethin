// HammerOfWrath::HammerOfWrath (unit main/SkillHammerOfWrath), on its own.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "list.h"

void objectAddToRunList(GameObject *o);
extern unsigned char wrathHammerCount;

#include "skill.h"

// A warhammer of frost that falls where it was cast; the rank picks how hard it hits and the skill how long it lasts.
HammerOfWrath::HammerOfWrath(Point3 at, short h, GameObject *caster, int r, Skill *sk) : GameObject(at, 0, 0)
{
    heading = h;
    if (caster)
        listOnewayLink(&owner, LINKS(caster), caster);
    rank = r;
    switch (r) {
    case 0:
        item::create("warhammer+frostburst10,10-20", &weapon, -1, 0);
        break;
    case 1:
        item::create("warhammer+frostburst12,12-24", &weapon, -1, 0);
        break;
    case 2:
        item::create("warhammer+frostburst14,14-26", &weapon, -1, 0);
        break;
    case 3:
        item::create("warhammer+frostburst16,16-28", &weapon, -1, 0);
        break;
    default:
        item::create("warhammer+frostburst18,18-30", &weapon, -1, 0);
        break;
    }
    rank++;
    flags |= 1;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_hammer.anm"), this, 1.0f);
    roll = 16384.0f;
    spot = pos;
    skill = sk;
    lifetime = sk->evaluateRampAtRank(1, rank) * 60;
    wrathHammerCount++;
}

// The particles of the unit.
#include "particle.h"
ParticleDef hammerofwrathParticle1(114, 127, 139, 75, 31, 43, 66, 0, 6.1f, 8.0f, 10.3f, 1, 1, 6, 0);
ParticleDef hammerofwrathParticle2(255, 200, 170, 128, 250, 225, 135, 0, 38.0f, 20.0f, 1.4f, 1, 2, 15, 0);
ParticleDef hammerofwrathParticle3(86, 126, 250, 134, 4, 63, 105, 0, 20.0f, 0.0f, 1.4f, 2, 2, 15, 0);
