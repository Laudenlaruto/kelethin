// SpellConeOfFrost::run (unit main/SkillConeOfFrost), on its own: the skill virtuals and the spell's layout are declared
// by what is used (same arrangement as spellconeoffrostctor.cpp).
#include "gameobject.h"
#include "player.h"
#include "list.h"
#include "item.h"
#include "vec.h"
#include "balance.h"

struct ParticleDef;
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float f);
void *blockAlloc(int size);
void blockFree(void *p);
float icos(int a);
float isin(int a);
extern int frameNm;
extern ParticleDef primary;
extern ParticleDef puff;
extern ParticleDef ice;

void lightUpdatePosition(Light *l);

template <class T> inline float randf(T *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// A spray of frost, puffs and ice shards fans out from p within the rank's angle, a damaging dummy projectile is
// launched every eighth frame, and the light pulses.
void SpellConeOfFrost::run(Point3 p, short heading)
{
    int spread = (int)(skill->evaluateRampAtRank(2, rank) * 182.04444f);
    float scale = skill->evaluateRampAtRank(1, rank) * 0.01f + 1.0f;
    Point3 vel, start;
    short a;
    float speed;
    for (int i = 0; i < 15; i++) {
        a = heading + (int)((randf(this) - 0.5f) * spread);
        speed = randf(this) * 74.0f * scale;
        vel.x = icos(a) * speed;
        vel.y = isin(a) * speed;
        vel.z = (randf(this) - 0.5f) * 6.0f * scale;
        start = p + vel * randf(this) * 0.016666666f;
        P_AddParticle(&primary, &p, &vel, 0.0f);
    }
    int wide = (int)(spread * 0.999977f);
    for (int i = 0; i < 6; i++) {
        a = heading + (int)((randf(this) - 0.5f) * wide);
        speed = (randf(this) * 0.2f + 0.9f) * 60.0f * scale;
        vel.x = icos(a) * speed;
        vel.y = isin(a) * speed;
        vel.z = (randf(this) - 0.5f) * 4.0f * scale;
        P_AddParticle(&puff, &p, &vel, 0.0f);
    }
    wide = (int)(spread * 1.748988f);
    if (eRand() % 5 == 0) {
        for (int i = 0; i < 24; i++) {
            a = heading + (int)((randf(this) - 0.5f) * wide);
            eRand();
            vel.x = icos(a) * 42.0f;
            vel.y = isin(a) * 42.0f;
            vel.z = (randf(this) - 0.5f) * 17.0f * scale;
            P_AddParticle(&ice, &p, &vel, 0.0f);
        }
    }
    if ((frameNm & 7) == 0) {
        a = heading + (int)((randf(this) - 0.5f) * spread);
        vel.x = icos(a) * 74.0f * 2.0f * scale;
        vel.y = isin(a) * 74.0f * 2.0f * scale;
        vel.z = 0.0f;
        float damage = spellDamage(skill->evaluateRampAtRank(0, rank), caster) * 0.13333333f;
        new (blockAlloc(sizeof(DummyDamager))) DummyDamager(p, vel, 0x2D, 10, 0x12, damage, 0x80C040, caster, 1);
    }
    lightSetRadius(&light, (int)(isin(frameNm * 1000) * 6.0f) + 108);
    lightUpdatePosition(&light);
}
