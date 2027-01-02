// SkillWizardBeam::getRankDescription (unit main/SkillWizardBeam).
#include "skill.h"
#include "balance.h"


static inline float scaled(int v)
{
    float x = (float)v;
    float y = x + x * 0.2f;
    return (float)(int)(y >= 0.0f ? y + 0.5f : y - 0.5f);
}

void SkillWizardBeam::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    int d = evaluateRampAtRank(3, level);
    if (c != 0)
        usprintf(buf, textGetString("wizardbeam_rankdesc2"), (float)a, scaled(a), (float)b, (float)c, (float)d, 0, 0, 0);
    else
        usprintf(buf, textGetString("wizardbeam_rankdesc1"), (float)a, scaled(a), (float)b, 0, 0, 0, 0, 0);
}
