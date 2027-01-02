// SkillFireFlares::getRankDescription (unit main/SkillFireFlares).
#include "skill.h"
#include "balance.h"


static inline float scaled(int v)
{
    float x = (float)v;
    float y = x + x * 0.2f;
    return (float)(int)(y >= 0.0f ? y + 0.5f : y - 0.5f);
}

void SkillFireFlares::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int b = spellDamage(evaluateRampAtRank(1, level), spellReader);
    int c = evaluateRampAtRank(2, level);
    int d = evaluateRampAtRank(3, level);
    if (b != 0)
        usprintf(buf, textGetString("fireflares_rankdesc3"), (float)a, scaled(a), (float)b, scaled(b), (float)d, (float)c, 0, 0);
    else if (d == 1)
        usprintf(buf, textGetString("fireflares_rankdesc1"), (float)a, scaled(a), (float)d, (float)c, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("fireflares_rankdesc2"), (float)a, scaled(a), (float)d, (float)c, 0, 0, 0, 0);
}
