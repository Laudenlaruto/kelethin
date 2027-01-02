// Unit main/SkillCharge: the text about the skill, and the particles of the unit.
#include "skill.h"
#include "particle.h"
#include "balance.h"


// Charge's rank text: the first value (and its +20% rounded), then the further ranked values the skill has, picking the
// longest of three texts.
void SkillCharge::getRankDescription(unsigned short *buf, int level)
{
    int a = strengthDamage(evaluateRampAtRank(0, level), spellReader);
    int b = strengthDamage(evaluateRampAtRank(1, level), spellReader);
    int c = evaluateRampAtRank(2, level);
    int d = evaluateRampAtRank(3, level);
    float t;
    if (d != 0 && c != 0 && b != 0) {
        unsigned short *s = textGetString("charge_rankdesc3");
        float fa = (float)a;
        float r1;
        float fb;
        float r2;
        t = fa + fa * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        fb = (float)b;
        t = fb + fb * 0.2f;
        r2 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fa, r1, fb, r2, (float)c, (float)d, 0, 0);
    } else if (c != 0 && b != 0) {
        unsigned short *s = textGetString("charge_rankdesc2");
        float fa = (float)a;
        float r1;
        float fb;
        float r2;
        t = fa + fa * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        fb = (float)b;
        t = fb + fb * 0.2f;
        r2 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fa, r1, fb, r2, (float)c, 0, 0, 0);
    } else {
        unsigned short *s = textGetString("charge_rankdesc1");
        float fa = (float)a;
        float r1;
        t = fa + fa * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fa, r1, 0, 0, 0, 0, 0, 0);
    }
}

// The particles of the unit.
ParticleDef chargeParticle(112, 133, 134, 127, 59, 32, 207, 116, 22.0f, 0.2f, 0.5f, 2, 1, 8, 0);
ParticleDef chargeHeat(35, 17, 114, 124, 55, 58, 99, 166, 92.0f, 0.9f, 0.15f, 2, 3, 8, 0);
ParticleDef chargeHit(112, 133, 207, 127, 207, 32, 32, 116, 22.0f, 0.0f, -0.5f, 2, 1, 8, 0);
