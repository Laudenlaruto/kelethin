// Unit main/SkillRiposte: the text about the skill, and the particles of the unit.
#include "skill.h"
#include "particle.h"
#include "balance.h"


static inline int scaleRound(int a, float k)
{
    float fa = a;
    float v = fa + fa * k;
    return v >= 0.0f ? (int)(v + 0.5f) : (int)(v - 0.5f);
}

// The text about the skill at a rank.
void SkillRiposte::getRankDescription(unsigned short *buf, int level)
{
    int a = strengthDamage(evaluateRampAtRank(0, level), spellReader);
    int c = riposteChance(evaluateRampAtRank(1, level), level, spellReader);
    usprintf(buf, textGetString("riposte_rankdesc"), (float)a, (float)scaleRound(a, 0.2f), (float)c, 0, 0, 0, 0, 0);
}

// The particles of the unit.
ParticleDef riposteParticle1(150, 150, 150, 150, 255, 0, 0, 0, 24.0f, 0.0f, 0.0f, 1, 1, 6, 0);
ParticleDef riposteParticle2(200, 200, 200, 50, 255, 0, 0, 0, 36.0f, -1.0f, 0.0f, 1, 1, 6, 0);
