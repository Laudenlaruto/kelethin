// SpellLightningWeapons::run (unit main/SkillLightningWeapons), on its own: the spell is declared here by what it defines.
#include "skillbase.h"
#include "spells.h"
#include "creature.h"
#include "net.h"
#include "player.h"
#include "vec.h"
#include "balance.h"

extern int frameNm;
void fxRunCreatureShock(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float f0,
                        float scale, float drift, unsigned int color);

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draws the square an area effect searches; switched off. Inferred, and listed in tools/fakematch_exceptions.txt: retail's frame keeps 16
// bytes for the stack arguments of a call that is not there and 128 unused bytes right before `found`. Four P_Line calls (ten arguments,
// two points each) that never run leave exactly that. What they drew is a guess.
static const int debugAreas = 0;

static inline float random01(Spell *s) { return (int)s->eRand() * 0.0000152587890625f; }

// Gives a weapon a lightning attribute, unless it has one already.
static inline void addBonus(Spell *s, item::description *it, int power)
{
    if (!it || getAttribute(it, 24))
        return;
    float v = power;
    v += v * random01(s) * 0.2f;
    int most = (int)v;
    int seconds = 31;
    int kind = 24;
    for (int i = 0; i < 4; i++) {
        if (it->attributes[i].type == -1 || it->attributes[i].type == kind) {
            item::attribute *a = &it->attributes[i];
            it->attributes[i].type = kind;
            it->attributes[i].value = power;
            it->attributes[i].v1 = most;
            a->v2 = seconds;
            break;
        }
    }
}

// While it lasts the caster is wrapped in lightning, and twice a second the players around get a lightning attribute on their weapons.
void SpellLightningWeapons::run(Point3 p, short heading)
{
    if (endFrame > frameNm) {
        if (frameNm < shockEnd) {
            fxRunCreatureShock(caster->getModel(), &((Creature *)caster)->animation, caster->pos, caster->heading, &((Creature *)caster)->fx, 4.999935627f, ((Creature *)caster)->speedScale,
                               ((Creature *)caster)->bodyOffset, 0x5E808080);
        }
        if (radius != 0 && frameNm % 30 == 0) {
            float r = radius;
            if (debugAreas) {
                P_Line(Point3(p.x - r, p.y - r, p.z), Point3(p.x + r, p.y - r, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(p.x + r, p.y - r, p.z), Point3(p.x + r, p.y + r, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(p.x + r, p.y + r, p.z), Point3(p.x - r, p.y + r, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(p.x - r, p.y + r, p.z), Point3(p.x - r, p.y - r, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            }
            GameObject *found[64];
            Point3 lo(p.x - r, p.y - r, p.z - r);
            Point3 hi(p.x + r, p.y + r, p.z + r);
            objectFindInBox(lo, hi, found, 64);
            GameObject *me = caster;
            for (int i = 0; found[i]; i++) {
                Player *o = (Player *)found[i];
                if (me != o && (o->flags & 0x40)) {
                    PlayerGold *pg = &player[o->slot];
                    item::description *second = pg->weaponSets[2];
                    item::description *first = pg->weaponSets[pg->weaponSet];
                    int power = spellDamage(skill->evaluateRampAtRank(3, rank), caster);
                    addBonus(this, first, power);
                    addBonus(this, second, power);
                }
            }
        }
    } else
        delete this;
}
