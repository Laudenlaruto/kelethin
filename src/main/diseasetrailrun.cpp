// DiseaseTrail::msg_run (unit main/SkillDiseaseTrail), on its own: the trail and its skill are declared here as far as it reads them.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "vec.h"
#include "attribute.h"
#include "insphere.h"
#include "balance.h"

extern int frameNm;
extern ParticleDef diseaseTrailParticle1;
extern ParticleDef diseaseTrailParticle2;
extern ParticleDef diseaseTrailParticle3;

#include "skill.h"

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draws the square an area effect searches; switched off. Inferred from the stack frame like the one in
// spelllightningweaponsrun.cpp, and listed in tools/fakematch_exceptions.txt.
static const int debugAreas = 0;

static inline float random01(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f; }

// A copy of a, scaled.
static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

// Gives off spores between its two ends. Four times a second it hurts what it reaches, except what its owner has nothing against, and it is
// gone once it has hurt something.
void DiseaseTrail::msg_run()
{
    if (frameNm < endFrame) {
        for (int i = 0; i < 1; i++) {
            float t = random01(this);
            Point3 at(pos.x * t + end.x * (1.0f - t), pos.y * t + end.y * (1.0f - t), pos.z * t + end.z * (1.0f - t));
            Point3 off;
            inSphere(this, &off);
            at += times(off, 10.0f);
            Point3 vel;
            inSphere(this, &vel);
            vel *= 6.0f;
            P_AddParticle(&diseaseTrailParticle1, &at, &vel, 0.0f);
        }
        for (int i = 0; i < 1; i++) {
            float t = random01(this);
            Point3 at(pos.x * t + end.x * (1.0f - t), pos.y * t + end.y * (1.0f - t), pos.z * t + end.z * (1.0f - t));
            Point3 off;
            inSphere(this, &off);
            at += times(off, 10.0f);
            Point3 vel;
            inSphere(this, &vel);
            vel *= 6.0f;
            P_AddParticle(&diseaseTrailParticle2, &at, &vel, 0.0f);
        }
        for (int i = 0; i < 2; i++) {
            float t = random01(this);
            Point3 at(pos.x * t + end.x * (1.0f - t), pos.y * t + end.y * (1.0f - t), pos.z * t + end.z * (1.0f - t));
            Point3 off;
            inSphere(this, &off);
            at += times(off, 10.0f);
            Point3 vel;
            inSphere(this, &vel);
            vel *= 12.0f;
            P_AddParticle(&diseaseTrailParticle3, &at, &vel, 0.0f);
        }
        if (frameNm % 15 == 0) {
            float r = 19.0f;
            if (debugAreas) {
                P_Line(Point3(pos.x - r, pos.y - r, pos.z), Point3(pos.x + r, pos.y - r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x + r, pos.y - r, pos.z), Point3(pos.x + r, pos.y + r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x + r, pos.y + r, pos.z), Point3(pos.x - r, pos.y + r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x - r, pos.y + r, pos.z), Point3(pos.x - r, pos.y - r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x - r, pos.y - r, pos.z + r), Point3(pos.x + r, pos.y - r, pos.z + r), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x + r, pos.y - r, pos.z + r), Point3(pos.x + r, pos.y + r, pos.z + r), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x + r, pos.y + r, pos.z + r), Point3(pos.x - r, pos.y + r, pos.z + r), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(pos.x - r, pos.y + r, pos.z + r), Point3(pos.x - r, pos.y - r, pos.z + r), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            }
            GameObject *found[64];
            Point3 lo(pos.x - r, pos.y - r, pos.z - r);
            Point3 hi(pos.x + r, pos.y + r, pos.z + r);
            objectFindInBox(lo, hi, found, 64);
            int any = 0;
            for (int i = 0; found[i]; i++) {
                GameObject *o = found[i];
                if ((o->flags & 0x28) == 0x20) {
                    GameObject *owner = 0;
                    if (source.first) {
                        owner = (GameObject *)source.first->object;
                        if (!((Creature *)owner)->isEnemy(o))
                            continue;
                    }
                    int value = spellDamage(skill->evaluateRampAtRank(0, rank), owner);
                    item::description weapon;
                    setAttribute(&weapon, 38, value, value, 0);
                    gameAttackResolver(o, owner, (float)value, (float)value + (float)value * random01(this) * 0.2f, 100000, 0, 0, 0x40, &weapon, false);
                    any = 1;
                }
            }
            if (any) {
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_distrail_hit.anm"), this, 1.0f);
                delete this;
            }
        }
    } else
        delete this;
}

// The particles of the unit.
#include "particle.h"
ParticleDef diseaseTrailParticle1(110, 100, 23, 100, 78, 66, 30, 5, 35.0f, 45.0f, 0.0f, 2, 0, 2, 0);
ParticleDef diseaseTrailParticle2(12, 12, 0, 78, 8, 40, 16, 5, 20.0f, 15.0f, 0.0f, 3, 0, 8, 0);
ParticleDef diseaseTrailParticle3(0, 0, 0, 254, 25, 25, 25, 0, 5.0f, 5.0f, 0.0f, 2, 0, 9, 0);
