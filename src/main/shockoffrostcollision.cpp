// ShockOfFrost::msg_collision (unit main/SkillShockOfFrost), on its own.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "attribute.h"
#include "balance.h"

// The first enemy of its caster it touches takes a hit worth the skill's value plus up to 20% more.
void ShockOfFrost::msg_collision(GameObject *other)
{
    last = 0;
    if (this->owner.first) {
        if (other->flags & 0x20) {
            GameObject *owner = (GameObject *)this->owner.first->object;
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
    int v = spellDamage(skill->evaluateRampAtRank(0, rank, &this->owner), this->owner.first ? this->owner.first->object : 0);
    item::description d;
    float range = (float)v * 0.2f;
    setAttribute(&d, 0x16, v, v + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
    gameAttackResolver(other, 0, 0.0f, 0.0f, 100000, 0, 0, 0, &d, false);
    last = other;
    hit = 1;
}
