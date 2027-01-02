// SpellFireWeapons::SpellFireWeapons (unit main/SkillFireWeapons), on its own: the skill virtuals and the spell's layout
// are declared by what is used (same arrangement as spelllightningweaponsctor.cpp).
#include "lightstruct.h"
#include "net.h"
#include "player.h"
#include "list.h"
#include "item.h"
#include "balance.h"

void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
extern unsigned int syncRandState;
extern int frameNm;

void lightAdd(Light *l);

inline void setAttribute(item::description *d, int type, int value, int v1, int v2)
{
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == -1 || d->attributes[i].type == type) {
            item::attribute *e = &d->attributes[i];
            d->attributes[i].type = type;
            e->value = value;
            d->attributes[i].v1 = v1;
            d->attributes[i].v2 = v2;
            break;
        }
    }
}
inline int roundInt(float f)
{
    if (f >= 0.0f)
        return (int)(f + 0.5f);
    return (int)(f - 0.5f);
}


#include "lightset.h"

// Puts fire damage on both weapon sets in use for as long as the spell lasts, with a flash and a glow.
SpellFireWeapons::SpellFireWeapons(int r, Creature *c, Skill *s) : Spell(r, c, s),
      light(c->pos, 255, 128, 0, 0, 0.0f, 0.649999f)
{
    rank = r;
    caster = c;
    skill = s;
    endFrame = frameNm + skill->evaluateRampAtRank(1, rank) * 60;
    radius = skill->evaluateRampAtRank(2, rank) * 12;
    startFrame = frameNm;
    PlayerGold *pg = &player[((Player *)caster)->slot];
    item::description *second = pg->weaponSets[2];
    item::description *first = pg->weaponSets[pg->weaponSet];
    int power = spellDamage(skill->evaluateRampAtRank(0, rank), caster);
    int length = skill->evaluateRampAtRank(1, rank) * 60;
    if (first && !getAttribute(first, 0x15))
        setAttribute(first, 0x15, power, roundInt((float)power + (float)power * 0.2f), length);
    if (second && !getAttribute(second, 0x15))
        setAttribute(second, 0x15, power, roundInt((float)power + (float)power * 0.2f), length);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_heatwpn.anm"), caster->pos, 1.0f);
}

// The particles of the unit.
#include "particle.h"
ParticleDef fireweaponsParticle1(295, 195, 111, 413, 226, 11, 14, -11, 4.0f, 6.0f, 0.0f, 2, 1, 0, 0);
ParticleDef fireweaponsParticle2(130, 116, 76, 87, 194, 120, 74, 0, 32.0f, 5.0f, 0.0f, 1, 1, 2, 0);
ParticleDef fireweaponsParticle3(0, 0, 0, 64, 34, 30, 21, 0, 30.0f, 50.0f, 3.0f, 1, 0, 6, 0);
