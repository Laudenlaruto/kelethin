// ColdArrowProjectile::msg_collision (main/ColdArrowProjectile), on its own like explodearrowcollision.cpp.
#include "skillobjects.h"
#include "gameobject.h"
#include "attribute.h"
#include "creature.h"
#include "light.h"
#include "net.h"
#include "player.h"
#include "balance.h"

// A random number from 0 to 1.
static inline float random01(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f; }

// Damages the enemy it hits by the skill's value plus up to a fifth, with a burst of ice. A player's arrow hits with the weapon's damage, carries the skill's value 2 as a cold attribute and, from level 11 and 16 on, an extra attack flag. A creature that is hit is tinted by half of value 3.
void ColdArrowProjectile::msg_collision(GameObject *other)
{
    if (!owner.first)
        return;
    int attack = 0x40;
    item::description weapon;
    if (owner.first && (((Creature *)owner.first->object)->flags & 0x40)) {
        if (other->flags & 0x01000040)
            return;
        if ((other->flags & 0x20) && (((Creature *)other)->flags64 & 0x04000000))
            return;
        addEffect(10, pos);
        if (level >= 16)
            attack |= 0x80000;
        else if (level >= 11)
            attack |= 0x40000;
        setAttribute(&weapon, 32, 100, spellDamage(skill->evaluateRampAtRank(2, level, &owner), owner.first->object), spellDamage(skill->evaluateRampAtRank(2, level, &owner), owner.first->object));
        gameAttackResolver(other, ((Creature *)owner.first->object), player[((Player *)owner.first->object)->slot].damageMin, player[((Player *)owner.first->object)->slot].damageMax, 100000, 0, 0, attack, &weapon, false);
    } else {
        if (!((Creature *)owner.first->object)->isEnemy(other))
            return;
        addEffect(10, pos);
        int base = skill->evaluateRampAtRank(0, level, &owner);
        int most = base + (int)(base * 0.2f * random01(this));
        gameAttackResolver(other, ((Creature *)owner.first->object), base, most, 100000, 0, 0, attack, 0, false);
    }
    if (other->flags & 0x20)
        ((Creature *)other)->flash.flashRed += skill->evaluateRampAtRank(3, level) / 2;
    terminate(2);
}
