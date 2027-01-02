// SpellFireWeapons::run (unit main/SkillFireWeapons), on its own: the spell is declared here by what it defines.
#include "skillbase.h"
#include "spells.h"
#include "creature.h"
#include "light.h"
#include "net.h"
#include "player.h"
#include "vec.h"
#include "insphere.h"
#include "balance.h"

extern int frameNm;
extern ParticleDef fireweaponsParticle1;
extern ParticleDef fireweaponsParticle2;
extern ParticleDef fireweaponsParticle3;

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draws the square an area effect searches; switched off. Inferred from the stack frame like the one in
// spelllightningweaponsrun.cpp, and listed in tools/fakematch_exceptions.txt.
static const int debugAreas = 0;

static inline float random01(Spell *s) { return (int)s->eRand() * 0.0000152587890625f; }

// Gives a weapon a fire attribute, unless it has one already.
static inline void addBonus(Spell *s, item::description *it, int power)
{
    if (!it || getAttribute(it, 21))
        return;
    float v = power;
    v += v * random01(s) * 0.2f;
    int most = (int)v;
    int seconds = 31;
    int kind = 21;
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

// The radius of a light, for the characters and for the world, and the falloff that goes with it.
static inline void setRadius(Light *l, float r)
{
    l->radius = r;
    l->worldRadius = r;
    float falloff = 1.0f / (r * r);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// For the first half second three bursts of fire fly off along the caster's heading. A light flickers in front of the caster and fades over
// the last half second. Twice a second the players around get a fire attribute on their weapons.
void SpellFireWeapons::run(Point3 p, short heading)
{
    if (endFrame > frameNm) {
        int left = endFrame - frameNm;
        if (frameNm - startFrame < 30) {
            int i;
            Point3 pos, vel;
            for (i = 0; i < 4; i++) {
                inSphere(this, &pos);
                pos *= 12.630075f;
                pos += p;
                vel.x = icos(heading);
                vel.y = isin(heading);
                vel.z = 0.0f;
                vel *= 7.447768f;
                vel += randomPoint(this);
                P_AddParticle(&fireweaponsParticle1, &pos, &vel, 0.0f);
            }
            for (i = 0; i < 5; i++) {
                inSphere(this, &pos);
                pos *= 12.627625f;
                pos += p;
                vel.x = icos(heading);
                vel.y = isin(heading);
                vel.z = 0.0f;
                vel *= 6.983932f;
                vel += randomPoint(this);
                P_AddParticle(&fireweaponsParticle2, &pos, &vel, 0.0f);
            }
            for (i = 0; i < 1; i++) {
                inSphere(this, &pos);
                pos *= 17.798759f;
                pos += p;
                vel.x = icos(heading);
                vel.y = isin(heading);
                vel.z = 0.0f;
                vel *= 6.718952f;
                vel += randomPoint(this);
                P_AddParticle(&fireweaponsParticle3, &pos, &vel, 0.0f);
            }
            setRadius(&light, (int)((isin(frameNm * 4000) + isin(frameNm * 2000)) * 4.0f) + 110);
        } else if (left > 30)
            setRadius(&light, (int)((isin(frameNm * 4000) + isin(frameNm * 2000)) * 4.0f) + 110);
        else
            setRadius(&light, left * 0.033333335f * 110.0f);
        light.x = icos(heading) * 18.0f;
        light.y = isin(heading) * 18.0f;
        light.z = 0.0f;
        *(Point3 *)&light.x += p;
        lightUpdatePosition(&light);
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
