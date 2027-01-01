// FireStormFlare::msg_run (main/SkillFireStorm), on its own.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "insphere.h"
#include "particle.h"
#include "vec.h"

extern int frameNm;
struct _worldHeader;
extern _worldHeader *world;
extern ParticleDef firestormParticle1, firestormParticle2, firestormParticle3;
float icos(int a);
float isin(int a);
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
void floorAdd(Point3 pos, short heading, float size, int a, int b);

// A burning boulder falls and leaves fire, sparks and smoke behind it. Where it lands a ring of fire spreads out, and it may scorch
// the ground.
void FireStormFlare::msg_run()
{
    if (!landed && endFrame > frameNm) {
        Point3 at, v;
        motion.z += -0.4f;
        pos += motion;
        for (int i = 0; i < size * 30.0f; i++) {
            inSphere(this, &at);
            at *= size * 8.799994f;
            at += pos;
            inSphere(this, &v);
            v *= 10.419806f;
            v.z *= 10.261909f;
            P_AddParticle(&firestormParticle1, &at, &v, 0.0f);
        }
        for (int i = 0; i < size * 18.0f; i++) {
            inSphere(this, &at);
            at *= size * 8.799994f;
            at += pos;
            inSphere(this, &v);
            v *= 5.06197f;
            v.z *= 7.171931f;
            P_AddParticle(&firestormParticle2, &at, &v, 0.0f);
        }
        for (int i = 0; i < size * 4.0f; i++) {
            inSphere(this, &at);
            at *= size * 8.799994f;
            at += pos;
            inSphere(this, &v);
            v *= 1.0f;
            P_AddParticle(&firestormParticle3, &at, &v, 0.0f);
        }
        if (pos.z - worldFindHeight(world, pos, radius) < 16.0f) {
            landed = 1;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_flares_hit.anm"), this, 1.0f);
        }
    } else if (ring < radius * 3.0f * size) {
        ring += 7;
        for (int i = 0; i < 85; i++) {
            int a = eRand();
            Point3 at(icos(a) * ring, isin(a) * ring, 0.0f);
            at += randomPoint(this) * 6.76f;
            at += pos;
            Point3 v = randomPoint(this);
            P_AddParticle(&firestormParticle1, &at, &v, 0.0f);
            P_AddParticle(&firestormParticle2, &at, &v, 0.0f);
        }
    } else {
        if (eRand() % 100 < 33) {
            pos.z -= 6.0f;
            floorAdd(pos, eRand(), size, 9, 0);
        }
        delete this;
    }
}

// The particles of the unit.
ParticleDef firestormParticle1(295, 195, 111, 413, 226, 11, 14, -11, 4.0f, 6.0f, 0.0f, 2, 1, 0, 0);
ParticleDef firestormParticle2(130, 116, 76, 87, 194, 120, 74, 0, 32.0f, 5.0f, 0.0f, 1, 1, 2, 0);
ParticleDef firestormParticle3(0, 0, 0, 64, 34, 30, 21, 0, 30.0f, 50.0f, 3.0f, 1, 0, 6, 0);
