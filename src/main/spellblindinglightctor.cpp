// SpellBlindingLight's constructor (unit main/SkillBlindingLight).
#include "player.h"
#include "list.h"
#include "vec.h"

extern int frameNm;

// Remembers who is blinded and when it wears off: the skill's third rank value, in seconds.
SpellBlindingLight::SpellBlindingLight(int r, Creature *a, Creature *c, Skill *s) : Spell(r, c, s)
{
    endFrame = frameNm + s->evaluateRampAtRank(2, r) * 60;
    attacker = a;
}
