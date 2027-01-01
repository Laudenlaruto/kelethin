// Unit main/SkillHolyShield: the text about the skill, and the particles of the unit.
#include "skill.h"
#include "particle.h"


// The text about the skill at a rank.
void SkillHolyShield::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    if (b >= 2)
        usprintf(buf, textGetString("holyshield_rankdesc2"), (float)a, (float)b, 0, 0, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("holyshield_rankdesc"), (float)a, (float)b, 0, 0, 0, 0, 0, 0);
}

// The particles of the unit.
ParticleDef hshit(102, 121, 303, 200, 20, 20, 126, 46, 12.0f, 0.0f, -0.3f, 0, 2, 4, 0);
