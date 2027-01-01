// Unit main/SkillRangerCriticalHit: the text about the skill, and the particles of the unit.
#include "skill.h"
#include "particle.h"


// "rangercriticalhit_rankdesc2"
void SkillRangerCriticalHit::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    if (b)
        usprintf(buf, textGetString("rangercriticalhit_rankdesc"), (float)a, (float)c, (float)b, 0, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("rangercriticalhit_rankdesc2"), (float)a, (float)c, (float)b, (float)b, (float)b, (float)b, (float)b, (float)b);
}

// The particles of the unit.
extern ParticleDef aura asm("aura_008D8470");
ParticleDef aura(107, 210, 209, 140, 198, 199, 244, 147, 2.0f, 1.0f, -2.0f, 2, 1, 5, 0);
