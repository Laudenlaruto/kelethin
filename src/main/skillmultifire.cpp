// SkillMultiFire::cast (main/SkillMultiFire), on its own: the missile weapon and item headers stay out of skill.h's way.
#include "skill.h"
#include "gameobject.h"
#include "creature.h"
#include "net.h"
#include "player.h"
#include "vec.h"

void *blockAlloc(int size);
float icos(int a);
float isin(int a);
extern unsigned int eRandState;

inline int randomNumber()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

// To the nearest int. The argument is evaluated twice.
#define ROUND(x) ((x) >= 0.0f ? (int)((x) + 0.5f) : (int)((x) - 0.5f))

// A flash, and a fan of arrows, all from about the same place. A player's arrows share the damage of his bow, those of the other creatures
// do the damage of the rank.
Spell *SkillMultiFire::cast(int rank, Creature *c, Point3 at, short heading)
{
    int bonus = 0;
    int weaponFlags = 0;
    int flags = 0;
    Point3 vel, start;
    start = at;
    int r = tweekRank(rank, 20);
    new (blockAlloc(sizeof(LightEffect))) LightEffect(at + Point3(0.0f, 0.0f, 20.0f), 124.0f, 115.0f, 204.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 130.09157f, 60.0f, 0.5f, 1.0f);
    int count = evaluateRampAtRank(2, r, c);
    short a = heading - (int)(count * 0.5f * 534.5f);
    float speed = evaluateRampAtRank(1, r, c);
    int least, most;
    if (c->flags & 0x40) {
        PlayerGold *p = &player[((Player *)c)->slot];
        item::description *weapon = p->weaponSets[p->weaponSet];
        float scale = evaluateRampAtRank(0, rank, c) * 0.01f;
        scale /= count;
        least = ROUND(player[((Player *)c)->slot].damageMin * scale);
        most = ROUND(player[((Player *)c)->slot].damageMax * scale);
        flags = 0x40000;
        bonus = item::getAttackBonus(weapon);
        weaponFlags = (int)weapon->flags;
    } else {
        least = evaluateRampAtRank(0, rank, c);
        float spread = least * 0.2f;
        most = least + ROUND(spread * (randomNumber() * 0.0000152587890625f));
    }
    for (int i = 0; i < count; i++) {
        vel.x = icos(a) * speed;
        vel.y = isin(a) * speed;
        vel.z = 0.0f;
        start.z = at.z - syncRand() * 0.0000152587890625f * 6.0f + -6.0f;
        new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(0, (_modelHeader *)item::globalItem[0].resource0,
                                                              (_texture *)item::globalItem[0].resource1, start, vel, a - 0x4000, c, 0, 0, least, most,
                                                              bonus, weaponFlags, 10000, flags | 0x40000000, 0);
        a += 0x42D;
    }
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_firearrow.anm"), c, 1.0f);
    return 0;
}

// The particles of the unit.
#include "particle.h"
extern ParticleDef trail asm("trail_008D7040");
ParticleDef trail(114, 132, 215, 28, 80, 45, 170, 0, 9.8f, 3.6f, -3.0f, 1, 2, 4, 0);
