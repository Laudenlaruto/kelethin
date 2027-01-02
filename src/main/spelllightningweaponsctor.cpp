// SpellLightningWeapons::SpellLightningWeapons (unit main/SkillLightningWeapons), on its own: the skill virtuals and the
// spell's layout are declared by what is used (same arrangement as spellancestralcallctor.cpp).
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


// Puts lightning damage on both weapon sets in use for as long as the spell lasts, with a flash and a glow.
SpellLightningWeapons::SpellLightningWeapons(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    rank = r;
    caster = c;
    skill = s;
    endFrame = frameNm + skill->evaluateRampAtRank(1, rank) * 60;
    radius = skill->evaluateRampAtRank(2, rank) * 12;
    shockEnd = (int)((float)frameNm + 29.99987793f);
    PlayerGold *pg = &player[((Player *)caster)->slot];
    item::description *second = pg->weaponSets[2];
    item::description *first = pg->weaponSets[pg->weaponSet];
    int power = spellDamage(skill->evaluateRampAtRank(0, rank), caster);
    int length = skill->evaluateRampAtRank(1, rank) * 60;
    if (first && !getAttribute(first, 0x18))
        setAttribute(first, 0x18, power, roundInt((float)power + (float)power * 0.2f), length);
    if (second && !getAttribute(second, 0x18))
        setAttribute(second, 0x18, power, roundInt((float)power + (float)power * 0.2f), length);
    ::new (blockAlloc(sizeof(LightEffect))) LightEffect(caster->pos, 111.0f, 112.0f, 154.0f, 255.0f, 33.0f, 30.0f, 54.0f, 205.0f, 110.0f, 0.0f, 0.600001f,
                    0.499998f, 0, 0);
    caster->glow.r2 = 0x6F;
    caster->glow.g2 = 0x70;
    caster->glow.b2 = 0x9A;
    caster->glow.pad = 0x1E;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_lightwpn.anm"), caster->pos, 1.0f);
}
