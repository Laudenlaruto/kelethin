// SpellRangerCriticalHit::run (unit main/SkillRangerCriticalHit).
#include "spells.h"
#include "creature.h"
#include "vec.h"
#include "light.h"
#include "net.h"
#include "insphere.h"

// A copy of a, scaled.
static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

static inline float distance(const Point3 &a, const Point3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;
    return sqrtf(x * x + y * y + z * z);
}

extern int frameNm;
extern int nmPlayersAlive;
extern int playersAlive[];
extern ParticleDef aura_008D8470;
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void lightUpdatePosition(Light *l);
Creature *netGetLocalObject(Creature *c);

#include "skill.h"

// The aura's pulse: the caster's light follows it, a ring of particles of the skill's range spins around the local player,
// and every other living player inside that range gets the effect too.
void SpellRangerCriticalHit::run(Point3 p, short heading)
{
    age -= 0.016666666f;
    if (age < 0.0f) {
        delete this;
        return;
    }
    runEffect((Creature *)caster);
    *(Point3 *)&light.x = caster->pos + Point3(0.0f, 0.0f, 60.0f);
    lightUpdatePosition(&light);
    Point3 v, pos;
    int r = rank;
    int range = skill->evaluateRampAtRank(1, rank) * 12;
    Creature *local = netGetLocalObject((Creature *)caster);
    P_OpenParticleSystem(particles);
    Matrix34 m;
    matMakeTransYaw(&m, local->pos + Point3(0.0f, 0.0f, 55.0f), 0);
    P_SetParticleSystemMatrix(particles, &m);
    int perRank = 1;
    for (int i = 0; i < r * perRank + 54; i++) {
        v = randomPoint(this);
        v *= 1.0f / sqrtf(dot(v, v));
        if (v.z < 0.0f)
            v.z = -v.z;
        pos = times(v, range);
        v = times(randomPoint(this), 0.0f);
        P_AddParticle(&aura_008D8470, &pos, &v, 0.0f);
    }
    P_CloseParticleSystem(particles);
    for (int i = 0; i < nmPlayersAlive; i++) {
        Creature *o = player[playersAlive[i]].creature;
        if (o == caster)
            continue;
        if (distance(caster->pos, o->pos) < range)
            runEffect(o);
    }
}
