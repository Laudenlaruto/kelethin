// SpellColdWeapons::run (unit main/SkillColdWeapons), on its own: the spell is declared here by what it defines.
#include "skillbase.h"
#include "spells.h"
#include "creature.h"
#include "net.h"
#include "player.h"
#include "vec.h"
#include "balance.h"

extern int frameNm;
extern ParticleDef coldweaponsParticle1;
extern ParticleDef coldweaponsParticle2;

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draws the square an area effect searches; switched off. Inferred from the stack frame like the one in
// spelllightningweaponsrun.cpp, and listed in tools/fakematch_exceptions.txt.
static const int debugAreas = 0;

static inline float random01(Spell *s) { return (int)s->eRand() * 0.0000152587890625f; }

// Gives a weapon a cold attribute, unless it has one already.
static inline void addBonus(Spell *s, item::description *it, int power)
{
    if (!it || getAttribute(it, 22))
        return;
    float v = power;
    v += v * random01(s) * 0.2f;
    int most = (int)v;
    int seconds = 31;
    int kind = 22;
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

// While it lasts the caster sheds frost, and twice a second the players around get a cold attribute on their weapons.
void SpellColdWeapons::run(Point3 p, short heading)
{
    if (endFrame > frameNm) {
        if (frameNm < frostEnd) {
            Point3 pos, vel;
            int i;
            for (i = 0; i < 6; i++) {
                pos.x = icos(eRand()) * 39.999554f * isin((eRand() >> 1) & 0xFFFF);
                pos.y = isin(eRand()) * 39.999554f * isin((eRand() >> 1) & 0xFFFF);
                pos.z = icos((eRand() >> 1) & 0xFFFF) * 39.999554f;
                pos += p;
                vel = p - pos;
                P_AddParticle(&coldweaponsParticle1, &pos, &vel, 0.0f);
            }
            for (i = 0; i < 2; i++) {
                pos.x = icos(eRand()) * 39.999554f * isin((eRand() >> 1) & 0xFFFF);
                pos.y = isin(eRand()) * 39.999554f * isin((eRand() >> 1) & 0xFFFF);
                pos.z = icos((eRand() >> 1) & 0xFFFF) * 39.999554f;
                pos += p;
                vel = p - pos;
                P_AddParticle(&coldweaponsParticle2, &pos, &vel, 0.0f);
            }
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
