// HolyBolt::HolyBolt (unit main/SkillDismissUndead), on its own.
#include "skillbase.h"
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "light.h"
#include "particle.h"
#include "vec.h"

float icos(int a);
float isin(int a);
void objectAddToRunList(GameObject *o);
extern int frameNm;

#include "lightset.h"

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}

// The bolt homes on the nearest undead, one in front of its caster before one behind him, or else flies on along the caster's heading. It leaves a
// trail.
HolyBolt::HolyBolt(Point3 at, int h, int rank, Creature *owner, Skill *sk) : Projectile(at, owner, 0),
      light(at, 0xAC, 0xFC, 0x1F4, -0x20, 120.0f, 0.0f)
{
    radius = 18.0f;
    heading = h;
    vel = Point3(icos(heading) * 350.0f, isin(heading) * 350.0f, 0.0f);
    skill = sk;
    this->rank = rank;
    flags |= 0x4001;
    endFrame = frameNm + sk->evaluateRampAtRank(2, rank) * 60;
    objectAddToRunList(this);

    Point3 lo(pos.x - 360.0f, pos.y - 360.0f, pos.z - 360.0f);
    Point3 hi(pos.x + 360.0f, pos.y + 360.0f, pos.z + 360.0f);
    GameObject *found[32];
    objectFindInBox(lo, hi, found, 32);
    int front = -1;
    int back = -1;
    float frontDist = 10000000.0f;
    float backDist = 10000000.0f;
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (o == this || o == owner || !(o->flags & 0x20))
            continue;
        float d = sqrtf(distanceSq(o->pos, pos));
        if ((d < frontDist || d < backDist) && *(char *)&((Creature *)o)->species == 0x10 && !(o->flags & 8)) {
            Point3 ahead(icos(owner->heading), isin(owner->heading), 0.0f);
            Point3 to(o->pos.x - owner->pos.x, o->pos.y - owner->pos.y, 0.0f);
            if (dot(ahead, to) > 0.0f) {
                front = i;
                frontDist = d;
            } else {
                back = i;
                backDist = d;
            }
        }
    }
    if (front != -1)
        target = found[front];
    else if (back != -1)
        target = found[back];
    else
        target = 0;
    if (target == 0) {
        goal.x = pos.x + icos(owner->heading) * 12.0f * 4000.0f;
        goal.y = pos.y + isin(owner->heading) * 12.0f * 4000.0f;
        goal.z = pos.z + 36.0f;
    }
    trail = P_StartTrail(4, 0x2EE, 0.322f, 4, 0x6B, 0x64, 0xEA, 0xAB);
    P_ExtendTrail(trail, pos + Point3(icos(heading) * 10.0f, isin(heading) * 10.0f, 0.0f));
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_dismiss.anm"), this, 1.0f);
}

// The particles of the unit.
ParticleDef dismissundeadParticle1(250, 200, 100, 255, 0, 0, 0, 0, 40.0f, 10.0f, -5.0f, 1, 1, 9, 0);
ParticleDef dismissundeadParticle2(255, 200, 170, 128, 250, 225, 135, 0, 38.0f, 20.0f, 1.4f, 1, 2, 15, 0);
ParticleDef dismissundeadParticle3(86, 126, 250, 134, 4, 63, 105, 0, 20.0f, 0.0f, 1.4f, 2, 2, 15, 0);
ParticleDef skullHitParticle(86, 126, 250, 255, 0, 0, 0, 0, 60.0f, 10.0f, -15.0f, 0, 1, 48, 0);
ParticleDef skullHitParticleLong(86, 126, 250, 255, 0, 0, 0, 0, 60.0f, 10.0f, -15.0f, 1, 1, 48, 0);
