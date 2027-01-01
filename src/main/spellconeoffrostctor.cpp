// SpellConeOfFrost's constructor (unit main/SkillConeOfFrost), on its own: the skill virtuals and the spell's layout
// are declared by what is used (same arrangement as spellcriticalhitctor.cpp).
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "item.h"

int P_CreateParticleSystem();
extern unsigned int syncRandState;

void lightAdd(Light *l);

void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);

void blockFree(void *p);

#include "lightset.h"
#include "vec.h"

// A pale blue light just above the caster while the cone is cast, and the cast sound.
SpellConeOfFrost::SpellConeOfFrost(int r, Creature *c, Skill *s) : Spell(r, c, s), light(c->pos + Point3(0.0f, 0.0f, 60.0f), 77, 76, 187, 0, 156.0f, 0.0f)
{
    sound = soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_cfrost.anm"), caster->pos, 1.0f);
}


void soundStopSound(int id);

// Stops the cast sound; the light and the spell's list are torn down by the members.
SpellConeOfFrost::~SpellConeOfFrost()
{
    soundStopSound(sound);
}

// The particles of the unit.
#include "particle.h"
ParticleDef primary(36, 30, 150, 51, 103, 123, 143, 0, 33.0f, 25.0f, -1.03f, 1, 1, 5, 0);
ParticleDef puff(110, 108, 105, 123, 63, 56, 141, 0, 54.0f, 70.0f, 0.07f, 1, 0, 6, 0);
ParticleDef ice(100, 154, 238, 103, 120, 117, 114, 4, 8.0f, 8.0f, -6.03f, 2, 0, 8, 0);
