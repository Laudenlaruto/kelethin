// SkillPoisonRain::getRankDescription (unit main/SkillPoisonRain), on its own.
#include "skill.h"
#include "balance.h"


static inline float scaled(int v)
{
    float x = (float)v;
    float y = x + x * 0.2f;
    return (float)(int)(y >= 0.0f ? y + 0.5f : y - 0.5f);
}

// Two texts, the second for a rank whose third value is not 1.
void SkillPoisonRain::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    if (c == 1)
        usprintf(buf, textGetString("poisonrain_rankdesc1"), (float)a, scaled(a), (float)b, (float)c, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("poisonrain_rankdesc2"), (float)a, scaled(a), (float)b, (float)c, 0, 0, 0, 0);
}
