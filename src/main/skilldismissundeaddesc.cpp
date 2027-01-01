// SkillDismissUndead::getRankDescription (unit main/SkillDismissUndead).
#include "skill.h"


static inline float scaled(int v)
{
    float x = (float)v;
    float y = x + x * 0.2f;
    return (float)(int)(y >= 0.0f ? y + 0.5f : y - 0.5f);
}

void SkillDismissUndead::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    usprintf(buf, textGetString("dismissundead_rankdesc"), (float)b, scaled(b), (float)a, scaled(a), (float)c, 0, 0, 0);
}
