// SpellHealing::run (unit main/SkillHealing).
#include "player.h"
#include "net.h"
#include "vec.h"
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

static inline float percent(int v) { return v * 0.01f; }

extern int frameNm;
extern int nmPlayersAlive;
extern int playersAlive[];
extern ParticleDef aura_008D7770;
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
Creature *netGetLocalObject(Creature *c);

#include "skillbase.h"
#include "spells.h"

// Heals every living player within the skill's range (the target by the per-frame amount, the others by a share of their
// own maximum), tints them green for the first second, and rains particles from a sphere around the local player.
void SpellHealing::run(Point3 p, short heading)
{
    int range = skill->evaluateRampAtRank(1, rank) * 12;
    int hit[4];
    int n = 0;
    Point3 v, pos;
    for (int i = 0; i < nmPlayersAlive; i++) {
        if (distance(caster->pos, player[playersAlive[i]].creature->pos) <= range)
            hit[n++] = playersAlive[i];
    }
    for (int j = 0; j < n; j++) {
        if (player[hit[j]].hp + 1.0f <= player[hit[j]].hpv.maxHp) {
            if (player[hit[j]].creature == target)
                player[hit[j]].hp += healPerFrame;
            else {
                int pct = skill->evaluateRampAtRank(2, rank);
                player[hit[j]].hp += player[hit[j]].hpv.maxHp * 0.0166502f * percent(pct);
            }
        }
        if (age < 0.0009889603f) {
            Creature *c = player[hit[j]].creature;
            c->glow.r = c->glow.r2 = 53;
            c->glow.g = c->glow.g2 = 20;
            c->glow.b = c->glow.b2 = 13;
            c->glow.pad = c->glow.a = 50;
        }
    }
    int count = rank * 25;
    int base = 45;
    Creature *local = netGetLocalObject(caster);
    P_OpenParticleSystem(particles);
    Matrix34 m;
    matMakeTransYaw(&m, local->pos + Point3(0.0f, 0.0f, 19.0f), frameNm * 0x5F);
    P_SetParticleSystemMatrix(particles, &m);
    for (int i = 0; i < count + base; i++) {
        v = randomPoint(this);
        v *= 1.0f / sqrtf(dot(v, v));
        if (v.z < 0.0f)
            v.z = -v.z;
        pos = times(v, range);
        v = times(randomPoint(this), 0.0f);
        P_AddParticle(&aura_008D7770, &pos, &v, 0.0f);
    }
    P_CloseParticleSystem(particles);
    age += 0.016666666f;
    if (age > 1.000989f)
        delete this;
}
