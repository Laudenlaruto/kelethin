// SpellCharge::getYawScale (main/SkillCharge).
#include "skill.h"
#include "spells.h"

float SpellCharge::getYawScale()
{
    return skill->evaluateRampAtRank(3, rank) * 0.016f;
}
