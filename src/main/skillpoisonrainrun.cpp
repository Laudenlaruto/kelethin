// PoisonRain::msg_run (unit main/SkillPoisonRain), on its own.
#include "skillobjects.h"
#include "vec.h"
#include "attribute.h"
#include "balance.h"

extern int frameNm;
extern ParticleDef poisonrainParticle1;
extern ParticleDef poisonrainParticle2;
void *blockAlloc(int size);
void soundStopSound(int id);
float worldFindPointHeight(_worldHeader *w, Point3 p);

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draws the square an area effect searches; switched off. Inferred from the stack frame like the one in
// spelllightningweaponsrun.cpp, and listed in tools/fakematch_exceptions.txt.
static const int debugAreas = 0;

static inline float random01(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f; }

// The area of a circle of radius r is this times r.
static inline float area(float r) { return r * 3.14159f; }
static inline float disc(float r, float density) { return density * r * area(r); }
// While the cloud lives it sprays drops from above and splashes on the ground, as many as its area asks for, and twice a second it
// poisons the enemies in reach. When it ends it lights up once and goes.
void PoisonRain::msg_run()
{
    if (start < frameNm) {
        if (frameNm < stop && source.first) {
            Point3 here = pos;
            for (int i = 0; i < disc(reach, 4.000432f) * 0.0069444441f; i++) {
                short a = eRand();
                float r = random01(this);
                Point3 p(icos(a) * (r * reach), isin(a) * (r * reach), 0.0f);
                p.z = 200.0f;
                p.z = p.z + (int)(eRand() % 200) + -100.0f;
                Point3 vel;
                vel.y = vel.x = 0.0f;
                vel.z = -80.0f;
                p.x += here.x;
                p.y += here.y;
                p.z += here.z;
                P_AddParticle(&poisonrainParticle1, &p, &vel, 0.0f);
            }
            for (int i = 0; i < disc(reach, 1.999662f) * 0.0069444441f; i++) {
                short a = eRand();
                float r = random01(this);
                Point3 p(icos(a) * (r * reach), isin(a) * (r * reach), 0.0f);
                Point3 vel(0.0f, 0.0f, 0.0f);
                vel.x = (int)(eRand() & 1) + -1.0f;
                vel.y = (int)(eRand() & 1) + -1.0f;
                vel.z = 0.0f;
                p.x += here.x;
                p.y += here.y;
                p.z += here.z;
                p.z = worldFindPointHeight(world, p) + 5.0f;
                P_AddParticle(&poisonrainParticle2, &p, &vel, 0.0f);
            }
            if (frameNm % 30 == 0) {
                float r = (int)reach;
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
                Creature *owner = (Creature *)source.first->object;
                for (int i = 0; found[i]; i++) {
                    GameObject *o = found[i];
                    if (owner->isEnemy(o)) {
                        int value = spellDamage(skill->evaluateRampAtRank(0, rank, &source), owner);
                        item::description weapon;
                        int most = value + (int)((float)value * random01(this) * 0.2f);
                        setAttribute(&weapon, 23, value, most, 0);
                        gameAttackResolver(o, owner, 0.0f, 0.0f, 100000, 0, 0, 0x40, &weapon, false);
                    }
                }
            }
        } else {
            soundStopSound(sound);
            new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 12.0f), 0.0f, 255.0f, 0.0f, 100.0f, 0.0f, 255.0f, 0.0f, 100.0f, reach * 2.0f, 0.0f, 0.65f, 0.5f, 0, 1);
            delete this;
        }
    }
}
