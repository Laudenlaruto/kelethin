// SkillHammerOfWrath::getRankDescription (main/SkillHammerOfWrath), on its own like skillholystrikedesc.cpp.
#include "skill.h"
#include "balance.h"


// x raised by a fifth, to the nearest whole number.
inline float raised(int value)
{
    float y = value + value * 0.2f;
    return (float)(int)(y >= 0.0f ? y + 0.5f : y - 0.5f);
}

// The damage of the hammer and of its blast, each from the value of the rank to a fifth more, and how long it stays.
void SkillHammerOfWrath::getRankDescription(unsigned short *buf, int level)
{
    int damage = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int blast = evaluateRampAtRank(1, level);
    int seconds = evaluateRampAtRank(2, level);
    usprintf(buf, textGetString("hammerofwrath_rankdesc"), (float)damage, raised(damage), (float)blast, raised(blast), (float)seconds, 0, 0, 0);
}
