// SpellDiseaseShield's constructor (unit main/SkillDiseaseShield), on its own for the same reasons as spellholyshieldctor.cpp.
#include "player.h"
#include "list.h"
#include "vec.h"
#include "insphere.h"

void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
extern int frameNm;
extern unsigned int syncRandState;

// Starts the shield: how long it lasts, and where its particles begin around the caster.
SpellDiseaseShield::SpellDiseaseShield(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    rank = r;
    caster = c;
    skill = s;
    frames = frameNm + s->evaluateRampAtRank(2, rank, c) * 0x3C;
    radius = skill->evaluateRampAtRank(1, rank, caster) * 0xC;
    for (int i = 0; i < 16; i++) {
        inSphere(this, &dirs[i]);
        dirs[i] *= caster->radius;
        inSphere(this, &vels[i]);
    }
    at = caster->pos;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_dishield.anm"), caster->pos, 1.0f);
}

// The particles of the unit.
#include "particle.h"
ParticleDef diseaseshieldParticle1(110, 100, 23, 100, 78, 66, 30, 5, 50.0f, 60.0f, 0.0f, 2, 0, 2, 0);
ParticleDef diseaseshieldParticle2(12, 12, 0, 78, 8, 40, 16, 5, 25.0f, 20.0f, 0.0f, 3, 0, 8, 0);
