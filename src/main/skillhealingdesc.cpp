// Unit main/SkillHealing: the text about the skill, and the particles of the unit.
#include "skill.h"
#include "particle.h"


// The text about the skill at a rank.
void SkillHealing::getRankDescription(unsigned short *buf, int level)
{
    if (level < 5)
        usprintf(buf, textGetString("healing_rankdesc1"), evaluateRampAtRank(0, level), 0, 0, 0, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("healing_rankdesc2"), evaluateRampAtRank(0, level), evaluateRampAtRank(1, level),
                 evaluateRampAtRank(2, level), 0, 0, 0, 0, 0);
}

// The particles of the unit.
extern ParticleDef aura asm("aura_008D7770");
ParticleDef aura(83, 82, 6, 57, 18, 31, 8, 40, 6.0f, 1.0f, -1.0f, 2, 1, 8, 0);
