// SpellUndeadShield's constructor and destructor (unit main/SkillUndeadShield), on their own: Spell's inlined base
// constructor and the Skill virtuals are not declared in the shared headers in a form that fits.
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "item.h"

void blockFree(void *p);
int P_CreateParticleSystem();
void P_DeleteParticleSystem(int id);
void soundStopSound(int id);
void soundMakePersistant(int id);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
extern int frameNm;
extern unsigned int syncRandState;

void lightAdd(Light *l);
void lightDeactivate(Light *l);

#include "lightset.h"

SpellUndeadShield::SpellUndeadShield(int r, Creature *c, Skill *s)
    : Spell(r, c, s), light(c->pos, 250, 200, 100, 150, 0.0f, 0.400001f)
{
    frames = frameNm + skill->evaluateRampAtRank(1, rank) * 60;
    power = 85;
    particles = P_CreateParticleSystem();
    sound = soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_unshield.anm"), caster->pos, 1.0f);
    soundMakePersistant(sound);
}

SpellUndeadShield::~SpellUndeadShield()
{
    soundStopSound(sound);
    sound = -1;
    P_DeleteParticleSystem(particles);
    lightDeactivate(&light);
}

// The particles of the unit.
#include "particle.h"
ParticleDef undeadshieldParticle1(86, 126, 250, 255, 4, 63, 105, 255, 20.0f, 0.0f, 1.0f, 0, 2, 15, 0);
ParticleDef undeadshieldParticle2(200, 200, 200, 50, 255, 0, 0, 0, 36.0f, -1.0f, 0.0f, 1, 1, 6, 0);
