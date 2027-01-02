// HolyStrike::msg_collision (unit main/SkillHolyStrike), on its own: the HolyStrike object as holystrikector.cpp has it.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "balance.h"

#define ROUND(x) ((x) >= 0.0f ? (int)((x) + 0.5f) : (int)((x) - 0.5f))

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// The first enemy of its owner that it touches is hurt by the skill's value for the rank (more against the undead) and up to 20%
// on top, and glows golden.
void HolyStrike::msg_collision(GameObject *other)
{
    int chance = hit;
    if (chance)
        return;
    if (source.first && !((Creature *)source.first->object)->isEnemy(other))
        return;
    if (other->flags & 0x40) {
        if ((int)eRand() < chance)
            return;
    } else if ((other->flags & 0x20) && (((Creature *)other)->flags64 & 0x200)) {
        return;
    }
    int damage;
    if (*(char *)&((Creature *)other)->species == 0x10)
        damage = skill->evaluateRampAtRank(1, rank);
    else
        damage = skill->evaluateRampAtRank(0, rank);
    item::description d;
    float least = spellDamage(damage, source.first ? source.first->object : 0);
    gameAttackResolver(other, source.first ? (GameObject *)source.first->object : 0, least,
                       ROUND(least + least * randf(this) * 0.2f + 0.5f), 100000, 0, 0, 0x80000, &d, false);
    Creature *victim = (Creature *)other;
    victim->glow.r = victim->glow.r2 = 255;
    victim->glow.g = victim->glow.g2 = 200;
    victim->glow.b = victim->glow.b2 = 135;
    victim->glow.a = victim->glow.pad = 64;
    hit = 1;
}
