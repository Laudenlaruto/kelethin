// SpellBlindingLight::run (unit main/SkillBlindingLight).
#include "spells.h"
#include "skillbase.h"
#include "creature.h"
#include "list.h"
#include "vec.h"
#include "balance.h"

extern int frameNm;

// While the light lasts, the blinded creature (caster), if alive, takes the skill's second rank value once a second
// (30 frames) from the attacker, up to 20% more; when it fades the spell deletes itself.
void SpellBlindingLight::run(Point3 p, short heading)
{
    if (frameNm < endFrame) {
        if (caster->hitPoints > 0.0f && frameNm % 30 == 0) {
            int dmg = spellDamage(skill->evaluateRampAtRank(1, rank), attacker);
            item::description d;
            float lo = dmg;
            float r = (int)eRand() * 0.0000152587890625f;
            float t = lo * r;
            t *= 0.2f;
            float hi = lo + t;
            gameAttackResolver(caster, attacker, (float)(dmg / 2), hi * 0.5f, 100000, 0, 0, 0x40, &d, false);
        }
    } else {
        delete this;
    }
}
