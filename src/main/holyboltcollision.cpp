// HolyBolt::msg_collision (unit main/SkillDismissUndead).
#include "skillbase.h"
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "vec.h"
#include "insphere.h"
#include "balance.h"

extern ParticleDef skullHitParticleLong;

// The first living thing it touches gets a flash, a burst of sparks and a damage roll (up to 20% more); if that kills it a
// lost soul rises from the bolt.
// A random number from 0 to 1.
static inline float random01(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f; }

void HolyBolt::msg_collision(GameObject *other)
{
    Creature *victim = (Creature *)other;
    if ((victim->flags & 0x20) && endFrame) {
        endFrame = 0;
        new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, 172.0f, 252.0f, 500.0f, -32.0f, 0, 0, 0, 0, 180.0f, 120.0f, 1.0f, 1.0f);
        float speed = 57.6f;
        for (int n = 0; n < 50; n++) {
            Point3 v;
            inSphere(this, &v);
            v *= speed;
            P_AddParticle(&skullHitParticleLong, &pos, &v, 0.0f);
        }
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_hit_mm.anm"), this, 1.0f);
        int base, amount;
        if ((char)victim->species == 0x10) {
            base = spellDamage(skill->evaluateRampAtRank(0, rank), owner.first ? owner.first->object : 0);
            amount = base + (int)(random01(this) * 0.2f * base);
        } else {
            base = spellDamage(skill->evaluateRampAtRank(1, rank), owner.first ? owner.first->object : 0);
            amount = base + (int)(random01(this) * 0.2f * base);
        }
        gameAttackResolver(other, owner.first ? (GameObject *)owner.first->object : 0, base, amount, 10000000, 0, 0, 0x200C040, 0, false);
        if (victim->hitPoints <= 0.0f)
            new (blockAlloc(sizeof(LostSoul))) LostSoul(pos, vel, heading, 0, 0, 1);
    }
}
