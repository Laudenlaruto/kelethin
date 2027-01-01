// SpellConeOfFire's constructor (unit main/SkillConeOfFire), on its own: same arrangement as spellconeoffrostctor.cpp.
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "item.h"

extern unsigned int syncRandState;

void lightAdd(Light *l);

void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
void soundMakePersistant(int id);

void blockFree(void *p);

#include "lightset.h"

// An orange light on the caster while the cone burns, and the cast sound (kept past a level change).
SpellConeOfFire::SpellConeOfFire(int r, Creature *c, Skill *s) : Spell(r, c, s),
      light(c->pos, 0xFF, 0x7D, 0, 0x42, 0.0f, 0.601f)
{
    sound = soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_cfire.anm"), caster->pos, 1.0f);
    soundMakePersistant(sound);
}

// The particles of the unit.
#include "particle.h"
ParticleDef coneoffireParticle1(295, 195, 111, 413, 226, 11, 14, -11, 4.0f, 6.0f, 0.0f, 2, 1, 0, 0);
ParticleDef coneoffireParticle2(130, 116, 76, 87, 194, 120, 74, 0, 25.0f, 85.0f, 0.0f, 1, 1, 6, 0);
ParticleDef coneoffireParticle3(0, 0, 0, 64, 34, 30, 21, 0, 0.0f, 80.0f, 0.0f, 2, 0, 6, 0);
