// SkillRepulseUndead::cast (unit main/SkillRepulseUndead), on its own.
#include "skill.h"
#include "gameobject.h"
#include "creature.h"
#include "vec.h"
#include "balance.h"

void *blockAlloc(int size);
float icos(int a);
float isin(int a);
void gameRadialDamage(GameObject *src, Point3 center, int damage, float inner, float radius, int hurtKind, int minDamage,
                      int ignoreMask);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);

// Sends a ring of lost souls outward from the caster, flashes a light and hurts the undead around.
Spell *SkillRepulseUndead::cast(int rank, Creature *c, Point3 at, short heading)
{
    Point3 vel;
    for (int angle = 0; angle < 0x10000; angle += 0x10000 / (rank + 4)) {
        vel.x = icos(angle) * 450.0f;
        vel.y = isin(angle) * 450.0f;
        vel.z = 50.0f;
        Point3 start = at + Point3(0.0f, 0.0f, 36.0f);
        new (blockAlloc(sizeof(LostSoul))) LostSoul(start, vel, angle, 0, 1, 0);
    }
    new (blockAlloc(sizeof(LightEffect))) LightEffect(at + Point3(0.0f, 0.0f, 36.0f), 100.0f, 100.0f, 255.0f, -96.0f, 0, 0, 0, 0, 120.0f, 360.0f, 0.0f, 1.0f);
    int damage = spellDamage(evaluateRampAtRank(0, rank), c);
    int range = evaluateRampAtRank(1, rank);
    gameRadialDamage(c, at, damage, (float)(range * 12), (float)(range * 24), 0x0A100900, 0x40, 0);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_repulse.anm"), at, 1.0f);
    return 0;
}

// The particles of the unit.
#include "particle.h"
ParticleDef repulseundeadParticle1(250, 200, 100, 255, 0, 0, 0, 0, 40.0f, 10.0f, -5.0f, 1, 1, 9, 0);
ParticleDef repulseundeadParticle2(255, 200, 170, 128, 250, 225, 135, 0, 38.0f, 20.0f, 1.4f, 1, 2, 15, 0);
ParticleDef repulseundeadParticle3(86, 126, 250, 134, 4, 63, 105, 0, 20.0f, 0.0f, 1.4f, 2, 2, 15, 0);
