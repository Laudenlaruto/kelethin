// SpellAncestralCall::posInAura (unit main/SkillAncestralCall), on its own: the skill virtuals and the spell's layout are
// declared by what is used (same arrangement as spellundeadshield.cpp).
#include "skillbase.h"
#include "list.h"
#include "item.h"
#include "vec.h"

#include "player.h"

float sqrtf(float x);

inline float distance(const Point3 *a, const Point3 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// Whether a point is within the reach of the call; fills in what it adds to the damage and the second value, as fractions.
int SpellAncestralCall::posInAura(Point3 *p, float *boost, float *unused)
{
    int reach = skill->evaluateRampAtRank(3, rank) * 12;
    if (distance(p, &caster->pos) <= reach) {
        if (boost)
            *boost = skill->evaluateRampAtRank(0, rank) * 0.01f;
        if (unused)
            *unused = skill->evaluateRampAtRank(1, rank) * 0.01f;
        return 1;
    }
    return 0;
}
