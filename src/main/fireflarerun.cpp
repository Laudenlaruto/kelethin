// FireFlare::msg_run (unit main/SkillFireFlares), on its own: the flare is declared here as far as it reads it.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "vec.h"
#include "attribute.h"
#include "insphere.h"
#include "balance.h"

extern int frameNm;
extern ParticleDef fireflaresParticle1;
extern ParticleDef fireflaresParticle2;
extern ParticleDef fireflaresParticle3;

#include "skill.h"

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draws the square an area effect searches; switched off. Inferred from the stack frame like the one in
// spelllightningweaponsrun.cpp, and listed in tools/fakematch_exceptions.txt.
static const int debugAreas = 0;

static inline float random01(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f; }

// A copy of a, scaled.
static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

// Burns in place, throwing out sparks, until an enemy comes near: that enemy is hurt, and with enough rank so is everyone around, and a ring
// of fire grows from where it stood.
void FireFlare::msg_run()
{
    if (!hidden) {
        Point3 at, vel;
        for (int i = 0; i < 6; i++) {
            inSphere(this, &at);
            at *= 8.835896f;
            at += pos;
            at.z += 0.000022f;
            inSphere(this, &vel);
            vel *= 7.089954f;
            P_AddParticle(&fireflaresParticle1, &at, &vel, 0.0f);
        }
        for (int i = 0; i < 7; i++) {
            inSphere(this, &at);
            at *= 8.835896f;
            at += pos;
            at.z += 0.000022f;
            inSphere(this, &vel);
            vel *= 6.852947f;
            vel.z *= 1.09898f;
            P_AddParticle(&fireflaresParticle2, &at, &vel, 0.0f);
        }
        for (int i = 0; i < 4; i++) {
            inSphere(this, &at);
            at *= 8.835896f;
            at += pos;
            at.z += 0.000022f;
            inSphere(this, &vel);
            vel *= 7.055969f;
            P_AddParticle(&fireflaresParticle3, &at, &vel, 0.0f);
        }
        if (frameNm % 10 == 0) {
            float r = (int)radius;
            if (debugAreas) {
                P_Line(Point3(pos.x - r, pos.y - r, pos.z), Point3(pos.x + r, pos.y - r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x + r, pos.y - r, pos.z), Point3(pos.x + r, pos.y + r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x + r, pos.y + r, pos.z), Point3(pos.x - r, pos.y + r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x - r, pos.y + r, pos.z), Point3(pos.x - r, pos.y - r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            }
            GameObject *found[64];
            Point3 lo(pos.x - r, pos.y - r, pos.z - r);
            Point3 hi(pos.x + r, pos.y + r, pos.z + r);
            objectFindInBox(lo, hi, found, 64);
            for (int i = 0; found[i]; i++) {
                GameObject *o = found[i];
                if (caster->isEnemy(o)) {
                    int value = spellDamage(skill->evaluateRampAtRank(0, rank), caster);
                    item::description weapon;
                    setAttribute(&weapon, 21, value, value + (int)((float)value * random01(this) * 0.2f), 0);
                    gameAttackResolver(o, caster, 0.0f, 0.0f, 100000, 0, 0, 0x40, &weapon, false);
                    hidden = 1;
                    hitPos = o->pos;
                    break;
                }
            }
            if (hidden)
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_flares_hit.anm"), this, 1.0f);
            if (hidden && skill->evaluateRampAtRank(1, rank)) {
                float r = (int)radius * 2;
                GameObject *found[64];
                Point3 lo(pos.x - r, pos.y - r, pos.z - r);
                Point3 hi(pos.x + r, pos.y + r, pos.z + r);
                objectFindInBox(lo, hi, found, 64);
                for (int i = 0; found[i]; i++) {
                    GameObject *o = found[i];
                    if (caster->isEnemy(o)) {
                        int value = spellDamage(skill->evaluateRampAtRank(1, rank), caster);
                        item::description weapon;
                        float damage = value;
                        int most = (int)(damage + damage * random01(this) * 0.2f);
                        setAttribute(&weapon, 21, value, most, 0);
                        gameAttackResolver(o, caster, 0.0f, 0.0f, 100000, 0, 0, 0x40, &weapon, false);
                    }
                }
            }
        }
    } else if (ring < radius * 3.0f && skill->evaluateRampAtRank(1, rank)) {
        ring += 7;
        for (int i = 0; i < 110; i++) {
            int angle = eRand();
            Point3 at(icos(angle) * ring, isin(angle) * ring, 0.0f);
            at += times(randomPoint(this), 6.78f);
            at += hitPos;
            Point3 vel = randomPoint(this);
            P_AddParticle(&fireflaresParticle1, &at, &vel, 0.0f);
            P_AddParticle(&fireflaresParticle2, &at, &vel, 0.0f);
        }
    } else
        delete this;
}

// The particles of the unit.
#include "particle.h"
ParticleDef fireflaresParticle1(295, 195, 111, 413, 226, 11, 14, -11, 4.0f, 6.0f, 0.0f, 2, 1, 0, 0);
ParticleDef fireflaresParticle2(130, 116, 76, 87, 194, 120, 74, 0, 32.0f, 5.0f, 0.0f, 1, 1, 2, 0);
ParticleDef fireflaresParticle3(0, 0, 0, 64, 34, 30, 21, 0, 30.0f, 50.0f, 3.0f, 1, 0, 6, 0);
