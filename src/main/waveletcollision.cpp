// WaveMaker::doWaveletCollision (main/Prop), on its own.
#include "gameobject.h"
#include "vec.h"

extern ParticleDef waveSplashBig;
extern ParticleDef waveSplashSmall;
extern int splashInfoBits[];            // one bit for each wavelet: it hits a wall

// The next random number of an object, 0 to 65535 (as eRand).
inline int roll(GameObject *o)
{
    o->seed = o->seed * 0x19660D + 0x3C6EF35F;
    return o->seed >> 16;
}

inline float chance(GameObject *o) { return roll(o) * (1.0f / 65536.0f); }

// The splash of a wavelet that hits the land: a big one at a wall, a small one on a beach.
void WaveMaker::doWaveletCollision(Point3 *at, int index)
{
    ParticleDef *def;
    float high, up;
    int n;
    int bit = 1 << (index & 31);
    if (splashInfoBits[index >> 5] & bit) {
        def = &waveSplashBig;
        high = 38.0f;
        up = 9.0f;
        n = 56;
    } else {
        def = &waveSplashSmall;
        high = 15.0f;
        up = 2.0f;
        n = 28;
    }
    for (int i = 0; i < n; i++) {
        Point3 vel, from;
        from = *at + Point3((chance(this) - 0.5f) * 25.0f, (chance(this) - 0.5f) * 25.0f, up);
        vel.x = (chance(this) - 0.5f) * 15.0f;
        vel.y = (chance(this) - 0.5f) * 15.0f;
        vel.z = chance(this) * high;
        P_AddParticle(def, &from, &vel, 0.0f);
    }
}
