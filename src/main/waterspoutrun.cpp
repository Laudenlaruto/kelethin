// WaterSpout::msg_run (unit main/WaterSpout).
#include "gameobject.h"

#include "particle.h"
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float t);

struct _worldHeader;
extern _worldHeader *world;
extern int frameNm;
int worldPerturbWater(_worldHeader *w, Point3 at, float strength, float radius);
void objectRemoveFromRunList(GameObject *o);

static inline void scale3(Point3 &v, float s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

static inline void add3(Point3 &v, const Point3 &o)
{
    v.x += o.x;
    v.y += o.y;
    v.z += o.z;
}

static inline void scale2(Point3 &v, float s)
{
    v.x *= s;
    v.y *= s;
}

static inline void add2(Point3 &v, const Point3 &o)
{
    v.x += o.x;
    v.y += o.y;
}

static inline void randomUnit(GameObject *o, Point3 &v)
{
    do {
        v.x = 2.0f * ((float)(int)o->eRand() * 0.0000152587890625f) - 1.0f;
        v.y = 2.0f * ((float)(int)o->eRand() * 0.0000152587890625f) - 1.0f;
        v.z = 2.0f * ((float)(int)o->eRand() * 0.0000152587890625f) - 1.0f;
    } while (v.x * v.x + v.y * v.y + v.z * v.z > 1.0f);
}

// Each frame the spout throws water and spray (foam every other frame), stirs the water below it
// every 32 frames, and leaves the run list after 30 frames without being drawn.
void WaterSpout::msg_run()
{
    static ParticleDef splashParticle(100, 110, 100, 113, 30, 40, 30, 20, 82.538f, 156.578f, 2.0f, 2, 0, 2, 0);
    static ParticleDef waterParticle(70, 83, 74, 59, 31, 43, 31, 55, 21.0f, 81.0f, -5.8f, 2, 0, 2, 0);
    static ParticleDef foamParticle(90, 102, 93, 59, 31, 40, 30, 55, -10.96f, 60.497f, -5.88f, 2, 1, 1, 0);

    for (int i = 0; i < 2; i++) {
        Point3 at;
        randomUnit(this, at);
        scale2(at, 8.2f);
        add2(at, pos);
        at.z = pos.z - 56.0f;
        at.x += jet.x * 4.0f;
        at.y += jet.y * 4.0f;
        Point3 vel;
        randomUnit(this, vel);
        scale3(vel, 1.48f);
        P_AddParticle(&splashParticle, &at, &vel, 0.0f);
    }
    for (int j = 0; j < 2; j++) {
        Point3 at;
        randomUnit(this, at);
        scale3(at, 8.2f);
        add3(at, pos);
        Point3 vel;
        randomUnit(this, vel);
        scale3(vel, 1.48f);
        vel.x += jet.x;
        vel.y += jet.y;
        P_AddParticle(&waterParticle, &at, &vel, 0.0f);
    }
    if ((frameNm ^ 1) & 1) {
        Point3 at;
        randomUnit(this, at);
        scale3(at, 8.25f);
        add3(at, pos);
        Point3 vel;
        randomUnit(this, vel);
        scale3(vel, 1.4f);
        vel.x += jet.x;
        vel.y += jet.y;
        P_AddParticle(&foamParticle, &at, &vel, 0.0f);
    }
    if ((frameNm & 0x1F) == 0) {
        Point3 at;
        at.x = pos.x + jet.x * 4.0f;
        at.y = pos.y + jet.y * 4.0f;
        at.z = pos.z - 56.0f;
        worldPerturbWater(world, at, 1043.0f, 24.0f);
    }
    if ((signed char)drawn > 30) {
        objectRemoveFromRunList(this);
        listed = 0;
    }
    drawn++;
}
