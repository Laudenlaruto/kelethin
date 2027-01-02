// Unit main/SkillGroundPound: the text about the skill, and the particles of the unit.
#include "skill.h"
#include "particle.h"
#include "balance.h"


// The text about the skill at a rank.
void SkillGroundPound::getRankDescription(unsigned short *buf, int level)
{
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    int d = evaluateRampAtRank(3, level);
    int lo, hi;
    getRampDamage(0, level, 0.2f, 0, &lo, &hi);
    lo = strengthDamage(lo, spellReader);
    hi = strengthDamage(hi, spellReader);
    if (c)
        usprintf(buf, textGetString("groundpound_rankdesc2"), (float)lo, (float)hi, (float)b, (float)c, (float)d, 0, 0, 0);
    else
        usprintf(buf, textGetString("groundpound_rankdesc1"), (float)lo, (float)hi, (float)b, 0, 0, 0, 0, 0);
}

// The particles of the unit.
ParticleDef dustParticle(74, 80, 141, 119, 44, 55, 297, 0, 21.0f, 0.2f, -6.0f, 3, 1, 9, 0);
extern ParticleDef sparkParticle asm("sparkParticle_008D6500");
ParticleDef sparkParticle(283, 164, 79, 127, 148, 100, 52, 0, 22.0f, 1.3f, -6.0f, 3, 1, 8, 0);
extern ParticleDef smokeParticle asm("smokeParticle_008D6550");
ParticleDef smokeParticle(87, 58, 31, 191, 9, 9, 9, 0, 26.0f, 55.0f, 1.5f, 3, 0, 6, 0);
extern ParticleDef splashParticle asm("splashParticle_008D65A0");
ParticleDef splashParticle(138, 163, 141, 93, 111, 161, 150, 0, 17.0f, 0.1f, -6.9f, 3, 0, 6, 0);
ParticleDef groundpoundParticle0(255, 0, 0, 255, 255, 0, 0, 255, 80.0f, 30.0f, 0.0f, 0, 3, 6, 0);
ParticleDef groundpoundParticle1(255, 0, 0, 255, 255, 0, 0, 255, 80.0f, 30.0f, 0.0f, 1, 3, 6, 0);
ParticleDef groundpoundParticle2(255, 0, 0, 255, 255, 0, 0, 255, 80.0f, 30.0f, 0.0f, 2, 3, 6, 0);
