// Unit main/SkillPoisonArrow: the text about the skill, and the particles of the unit.
#include "skill.h"
#include "particle.h"
#include "balance.h"


// The text about the skill at a rank.
void SkillPoisonArrow::getRankDescription(unsigned short *buf, int level)
{
    int x = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int y = evaluateRampAtRank(2, level);
    int z = evaluateRampAtRank(3, level);
    if (y == 1)
        usprintf(buf, textGetString("poisonarrow_rankdesc1"), (float)x, (float)y, (float)z, 0, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("poisonarrow_rankdesc2"), (float)x, (float)y, (float)z, 0, 0, 0, 0, 0);
}

// The particles of the unit.
ParticleDef poisonSmoke(41, 107, 5, 104, 28, 100, 49, 0, 38.0f, 54.2f, 0.9f, 0, 1, 2, 0);
ParticleDef poisonFleck(103, 119, 31, 100, 9, 9, 9, 33, 7.0f, 5.0f, 0.0f, 1, 2, 6, 0);
ParticleDef poisonPoof(58, 127, 0, 143, 38, 141, 3, 11, 9.0f, 18.2f, 0.0f, 3, 2, 6, 0);
