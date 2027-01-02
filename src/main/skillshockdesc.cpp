// Unit main/SkillShock: the text about the skill, and the particles of the unit.
#include "skill.h"
#include "particle.h"
#include "balance.h"


// The text about the skill at a rank.
void SkillShock::getRankDescription(unsigned short *buf, int level)
{
    int n = evaluateRampAtRank(1, level) + 1;
    int lo, hi;
    getRampDamage(0, level, 0.2f, 0, &lo, &hi);
    lo = spellDamage(lo, spellReader);
    hi = spellDamage(hi, spellReader);
    if (n >= 2)
        usprintf(buf, textGetString("shock_rankdesc2"), (float)lo, (float)hi, (float)n, 0, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("shock_rankdesc1"), (float)lo, (float)hi, 0, 0, 0, 0, 0, 0);
}

// The particles of the unit.
extern ParticleDef ballParticle asm("ballParticle_008D6320");
ParticleDef ballParticle(164, 148, 343, 90, 111, 117, 216, 0, 6.0f, 3.0f, 0.03f, 0, 1, 4, 0);
extern ParticleDef ballSmokeParticle asm("ballSmokeParticle_008D6370");
ParticleDef ballSmokeParticle(111, 112, 154, 80, 33, 30, 28, 0, 8.0f, 75.0f, 0.1f, 2, 0, 6, 0);
