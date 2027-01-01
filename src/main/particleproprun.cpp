// ParticleProp::msg_run (main/Prop), on its own.
#include "gameobject.h"
#include "vec.h"

extern ParticleDef trailParticleFire2;
extern ParticleDef trailParticleSmoke;

// The next random number of an object, 0 to 65535 (as eRand).
inline int roll(GameObject *o)
{
    o->seed = o->seed * 0x19660D + 0x3C6EF35F;
    return o->seed >> 16;
}

// A direction by chance: a point of the unit ball, with the chance of the object.
inline void randomInBall(GameObject *o, Point3 *v)
{
    do {
        v->x = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
        v->y = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
        v->z = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (v->x * v->x + v->y * v->y + v->z * v->z > 1.0f);
}

// A burning piece: fire and smoke rise from it as it flies; it goes when its time is nearly over.
void ParticleProp::msg_run()
{
    for (int i = 0; i < 1; i++) {     // one a frame: retail counts it (s5, 0x00148140 on)
        Point3 vel, at;
        randomInBall(this, &vel);
        vel *= 2.0f;
        vel.z += 4.8f;
        randomInBall(this, &at);
        at *= 2.0f;
        if (at.z < 0.0f)
            at.z = -at.z;
        at.x += pos.x;
        at.y += pos.y;
        at.z += pos.z;
        P_AddParticle(&trailParticleFire2, &at, &vel, 0.0f);
        at.x += vel.x * 4.0f;
        at.y += vel.y * 4.0f;
        at.z += vel.z * 4.0f;
        P_AddParticle(&trailParticleSmoke, &at, &vel, 0.0f);
    }
    Prop::msg_run();
    if (restTime < 10)
        delete this;
}
