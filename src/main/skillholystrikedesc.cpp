// SkillHolyStrike::getRankDescription (unit main/SkillHolyStrike).
#include "skill.h"
#include "balance.h"


static inline float scaled(int v)
{
    float x = (float)v;
    float y = x + x * 0.2f;
    return (float)(int)(y >= 0.0f ? y + 0.5f : y - 0.5f);
}

void SkillHolyStrike::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int b = spellDamage(evaluateRampAtRank(1, level), spellReader);
    int c = evaluateRampAtRank(2, level);
    if (c != 0)
        usprintf(buf, textGetString("holystrike_rankdesc2"), (float)a, scaled(a), (float)b, scaled(b), (float)c, 0, 0, 0);
    else
        usprintf(buf, textGetString("holystrike_rankdesc1"), (float)a, scaled(a), (float)b, scaled(b), 0, 0, 0, 0);
}
