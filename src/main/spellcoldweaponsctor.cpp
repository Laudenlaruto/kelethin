// SpellColdWeapons::SpellColdWeapons (unit main/SkillColdWeapons), on its own: the skill virtuals and the spell's layout
// are declared by what is used (same arrangement as spelllightningweaponsctor.cpp).
#include "gameobject.h"
#include "net.h"
#include "player.h"
#include "list.h"
#include "item.h"
#include "balance.h"

void *blockAlloc(int size);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
extern unsigned int syncRandState;
extern int frameNm;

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


// Puts cold damage on both weapon sets in use for as long as the spell lasts, with a blue flash and glow.
SpellColdWeapons::SpellColdWeapons(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    rank = r;
    caster = c;
    skill = s;
    endFrame = frameNm + skill->evaluateRampAtRank(1, rank) * 60;
    radius = skill->evaluateRampAtRank(2, rank) * 12;
    frostEnd = (int)((float)frameNm + 22.499685f);
    PlayerGold *pg = &player[((Player *)caster)->slot];
    item::description *second = pg->weaponSets[2];
    item::description *first = pg->weaponSets[pg->weaponSet];
    int power = spellDamage(skill->evaluateRampAtRank(0, rank), caster);
    int length = skill->evaluateRampAtRank(1, rank) * 60;
    if (first && !getAttribute(first, 0x16))
        setAttribute(first, 0x16, power, roundInt((float)power + (float)power * 0.2f), length);
    if (second && !getAttribute(second, 0x16))
        setAttribute(second, 0x16, power, roundInt((float)power + (float)power * 0.2f), length);
    ::new (blockAlloc(sizeof(LightEffect))) LightEffect(caster->pos, 45.0f, 50.0f, 255.0f, 200.0f, 108.0f, 125.0f, 244.0f, 200.0f, 100.0f, 0.0f, 0.6209999919f,
                    0.4999929965f, 0, 0);
    caster->glow.r2 = 0x2D;
    caster->glow.g2 = 0x32;
    caster->glow.b2 = 0xFF;
    caster->glow.pad = 0;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_coldwpn.anm"), caster->pos, 1.0f);
}

// The particles of the unit.
#include "particle.h"
ParticleDef coldweaponsParticle1(100, 210, 235, 140, 198, 199, 244, 140, 4.0f, 0.0f, -2.0f, 1, 1, 5, 0);
ParticleDef coldweaponsParticle2(100, 139, 255, 255, 198, 199, 244, 255, 7.0f, 0.0f, -8.3f, 1, 0, 5, 0);
