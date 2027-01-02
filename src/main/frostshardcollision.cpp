// FrostShard::msg_collision (unit main/SkillShockOfFrost), on its own.
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "attribute.h"
#include "balance.h"

#include "skill.h"
#include "frostshard.h"

// The first enemy of its caster it touches (other than its own target) takes a hit worth the skill's value for the rank
// plus up to 20% more.
void FrostShard::msg_collision(GameObject *other)
{
    GameObject *owner = 0;
    if (hit == 0 && other != target) {
        if (this->owner.first) {
            if (other->flags & 0x20) {
                owner = (GameObject *)this->owner.first->object;
                if (!((Creature *)owner)->isEnemy(other))
                    return;
            } else {
                hit = 1;
            }
        } else if (!(other->flags & 0x20)) {
            hit = 1;
        }
        if (other) {
            if (other->flags & 0x40) {
                if ((int)eRand() < 0)
                    return;
            } else if ((other->flags & 0x20) && (((Creature *)other)->flags64 & 0x200)) {
                return;
            }
        }
        int v = spellDamage(skill->evaluateRampAtRank(2, rank, &this->owner), owner);
        item::description d;
        float range = (float)v * 0.2f;
        setAttribute(&d, 0x16, v, v + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
        gameAttackResolver(other, owner, 0.0f, 0.0f, 100000, 0, 0, 0, &d, false);
        hit = 1;
    }
}
