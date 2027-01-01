// SpellConeOfFire::~SpellConeOfFire (unit main/SkillConeOfFire), on its own.
#include "skillbase.h"
#include "spells.h"
#include "list.h"
#include "item.h"

#include "creature.h"

void lightDeactivate(Light *l);

void *lumpFindResource(char *lump, char *name);
struct AnimationHeader;
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
void soundStopSound(int id);

void blockFree(void *p);

// Stops the cast sound, puts the light out and plays the cone's end sound where the caster stands.
SpellConeOfFire::~SpellConeOfFire()
{
    soundStopSound(sound);
    sound = -1;
    lightDeactivate(&light);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_cfire_end.anm"), caster->pos, 1.0f);
}
