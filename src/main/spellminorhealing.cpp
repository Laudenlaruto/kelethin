// The Minor Healing spell (main/SkillMinorHealing); the skill is in skillminorhealing.cpp, whose skill.h declares a
// different Spell base than creature.h.
#include "spells.h"
#include "net.h"
#include "player.h"

void SpellMinorHealing::run(Point3 p, short heading)
{
    age += 0.016666666f;
    int who = target->slot;
    if (player[who].hp + 1.0f <= player[who].hpv.maxHp)
        player[who].hp += healPerFrame;
    if (age < 0.49999595f) {
        target->glow.r = target->glow.r2 = 0x68;
        target->glow.g = target->glow.g2 = 0x6B;
        target->glow.b = target->glow.b2 = 0x40;
        target->glow.a = 0x3F;
    }
    if (age > 1.499996f)
        delete this;
}
