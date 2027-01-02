// SkillBlindingLight::getRankDescription (unit main/SkillBlindingLight).
#include "skill.h"
#include "balance.h"


static inline float scaled(int v)
{
    float x = (float)v;
    float y = x + x * 0.2f;
    return (float)(int)(y >= 0.0f ? y + 0.5f : y - 0.5f);
}

void SkillBlindingLight::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = spellDamage(evaluateRampAtRank(1, level), spellReader);
    int c = evaluateRampAtRank(2, level);
    int d = evaluateRampAtRank(3, level);
    usprintf(buf, textGetString("blindinglight_rankdesc"), (float)a, (float)b, scaled(b), (float)c, (float)d, 0, 0, 0);
}
