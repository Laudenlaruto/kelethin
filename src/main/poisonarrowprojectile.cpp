// PoisonArrowProjectile (main/SkillPoisonArrow's projectile).
#include "skillobjects.h"
#include "skillbase.h"
#include "gameobject.h"
#include "creature.h"
#include "net.h"
#include "player.h"
#include "balance.h"

extern ParticleDef poisonPoof;

// (Defined before terminate, which it calls, as in the original: below it the last branch comes out as a plain `beqz`.)
// Damages the enemy it hits, by the skill's value plus up to a fifth. A player's arrow adds the weapon's damage and, from level 11 and 16
// on, an extra attack flag. A creature that is hit is tinted by the skill's value 3, and the arrow ends.
// A random number from 0 to 1.
static inline float random01(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f; }

void PoisonArrowProjectile::msg_collision(GameObject *other)
{
    if (!owner.first)
        return;
    int base = spellDamage(skill->evaluateRampAtRank(0, level, &owner), owner.first->object);
    int most = base + (int)(base * 0.2f * random01(this));
    int attack = 0x10040;
    if (((Creature *)owner.first->object)->flags & 0x40) {
        if (other->flags & 0x01000040)
            return;
        if ((other->flags & 0x20) && (((Creature *)other)->flags64 & 0x04000000))
            return;
        if (level >= 16)
            attack = 0x90040;
        else if (level >= 11)
            attack = 0x50040;
        gameAttackResolver(other, ((Creature *)owner.first->object), player[((Player *)owner.first->object)->slot].damageMin + base, player[((Player *)owner.first->object)->slot].damageMax + base, 100000, 0, 0, attack, 0, false);
    } else {
        if (!((Creature *)owner.first->object)->isEnemy(other))
            return;
        gameAttackResolver(other, ((Creature *)owner.first->object), base, most, 100000, 0, 0, attack, 0, false);
    }
    if (other->flags & 0x20)
        ((Creature *)other)->flash.flashBlue = skill->evaluateRampAtRank(3, level);
    terminate(2);
}

// Ends the arrow once: a ring of poison particles, a gas cloud scaled by the skill's rank and a sound.
void PoisonArrowProjectile::terminate(int hit)
{
    if (done)
        return;
    Point3 v;
    *(int *)&v.z = 0;
    for (int i = 0; i <= 0xFFFF; i += 0x135) {
        v.x = icos(i) * 9.0f;
        v.y = isin(i) * 9.0f;
        P_AddParticle(&poisonPoof, &pos, &v, 0.0f);
    }
    if (owner.first) {
        void *n = blockAlloc(sizeof(poisonGasSpell));
        if (n) {
            int a = skill->evaluateRampAtRank(2, level) * 12;
            int b = skill->evaluateRampAtRank(3, level) * 60;
            new (n) poisonGasSpell(pos, b, a, 0, (GameObject *)owner.first->object, arrowGas(5, skill->evaluateRampAtRank(0, level), owner.first->object));
        }
    }
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_poisarrow_hit.anm"), this, 1.0f);
    objectAddToDeleteList(this);
    done = 1;
}
