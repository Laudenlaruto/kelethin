// WaveMaker::msg_run (main/Prop), on its own.
#include "gameobject.h"
#include "line.h"
#include "math3d.h"
#include "vec.h"

extern ParticleDef waveMainParticle;
extern ParticleDef waveMainAlternate;
extern ParticleDef waveRandomFoam;
extern ParticleDef waveTrail;
extern ParticleDef waveSplashBig;
extern ParticleDef waveSplashSmall;
extern ParticleDef waveFroth;
extern int splashInfoBits[];            // one bit for each wavelet: it hits a wall
extern unsigned char range[];           // how many steps of 24 each wavelet runs before it meets the land, 0 when it never does
bool gamePositionVisible(Point3 *at, float reach);
void P_UpdateParticleType(ParticleDef *def, int r0, int g0, int b0, int a0, int r1, int g1, int b1, int a1, float size, float grow, float fall, int a, int b,
                          int c, void (*move)(void *));

// The next random number of an object, 0 to 65535 (as eRand).
inline int roll(GameObject *o)
{
    o->seed = o->seed * 0x19660D + 0x3C6EF35F;
    return o->seed >> 16;
}

inline float chance(GameObject *o) { return roll(o) * (1.0f / 65536.0f); }

inline void between(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = a.x - b.x;
    way->y = a.y - b.y;
    way->z = a.z - b.z;
}

// One of `n` numbers by chance.
inline int oneOf(GameObject *o, int n) { return roll(o) % n; }

inline void setPoint(Point3 *p, float x, float y, float z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}

// Makes the length of a vector one; returns what it was.
inline float normalize(Point3 *v)
{
    float length = sqrtf(dot(*v, *v));
    *v *= 1.0f / length;
    return length;
}

// One frame of the waves: they come in from the line, 1.75 units a frame, each wavelet turned as the line is where it is. It leaves froth in front of it,
// splashes where it meets the land and runs back from there. When none is left the next wave starts.
void WaveMaker::msg_run()
{
    static char firstTime = 1;
    Point3 p, spot, q, drift, step;
    Point3 at[50];
    Point3 way[50];
    float length[50];
    Matrix33 turn;
    float speed = 1.7572854f;
    age++;
    float gone = age * speed;
    int seen = 0;
    int left = 0;
    int n = 0;
    int i;
    for (i = 0; i < line->count; i++) {
        at[i] = line->points[i].pos + line->points[i].bisect * gone;
        at[i].z = waterHeight;
        if (i) {
            between(&way[i - 1], at[i], at[i - 1]);
            length[i - 1] = normalize(&way[i - 1]);
        }
    }
    if (line->closed) {
        between(&way[i - 1], at[0], at[i - 1]);
        length[i - 1] = normalize(&way[i - 1]);
    }
    drift.z = 0.0f;
    drift.x = (chance(this) - 0.5f) * 3.0f;
    drift.y = (chance(this) - 0.5f) * 3.0f;
    for (i = 0; i < line->count; i++) {
        float part = length[i] / line->points[i].seg;
        p = at[i];
        float far = 0.0f;
        float size = part * 17.0f;
        step = way[i] * size;
        for (; far < length[i]; far += size, p += step, n++) {
            int run = range[n] * 24;
            getWaveletMat(i, far / length[i], &turn);
            int often = 4;              // froth in every fourth frame at a wall, else in every ninth
            int word = splashInfoBits[n >> 5];
            int bit = 1 << (n & 31);
            int every = 9;
            if (word & bit)
                every = often;
            if (oneOf(this, every) == 0) {
                q = p + Point3(-turn.m[3], -turn.m[4], 0.0f) * (run - gone - chance(this) * 24.0f);
                if (gamePositionVisible(&q, 503.0f)) {
                    spot = q;
                    spot.x += (chance(this) - 0.5f) * 12.0f;
                    spot.y += (chance(this) - 0.5f) * 12.0f;
                    P_AddParticle(&waveFroth, &spot, &drift, 0.0f);
                    if (oneOf(this, 55) == 0)
                        worldPerturbWater(world, spot, 394.0f, 5.0f);
                }
            }
            if (part < 0.75f && (n & 1))
                continue;
            if (run + 288 < gone)
                continue;
            left++;
            if (gamePositionVisible(&p, 503.0f)) {
                float before = run - 15 - gone;
                if (before >= 0.0f && before < speed) {
                    setPoint(&spot, -turn.m[3] * 15.0f, -turn.m[4] * 15.0f, 0.0f);
                    spot += p;
                    doWaveletCollision(&spot, n);
                }
                if (gone < run) {
                    doWavelet(&p, &turn, seen);
                } else {
                    float back = gone - run;
                    back += back * 20.0f * (1.0f / 60.0f);
                    spot = p - Point3(-turn.m[3], -turn.m[4], 0.0f) * back;
                    doWaveletReflection(&spot);
                }
                seen++;
            }
        }
    }
    if (!seen && left < f75C)
        age = 0;
    f754 += f756;
    if (firstTime) {
        firstTime = 0;
        P_UpdateParticleType(&waveMainParticle, 103, 118, 143, 80, 99, 116, 121, 24, 26.78233f, 83.75633f, -0.746956f, 1, 0, 2, 0);
        P_UpdateParticleType(&waveMainAlternate, 65, 80, 93, 84, 103, 148, 111, 15, 71.0f, 182.61461f, -3.521964f, 2, 0, 2, 0);
        P_UpdateParticleType(&waveRandomFoam, 79, 85, 74, 62, 67, 99, 89, 0, 28.053904f, 146.48247f, -3.582987f, 3, 1, 2, 0);
        P_UpdateParticleType(&waveTrail, 118, 127, 128, 81, 129, 132, 137, 0, 8.57582f, 5.721496f, 0.0f, 3, 0, 2, 0);
        P_UpdateParticleType(&waveSplashBig, 104, 103, 130, 93, 72, 76, 74, 0, 7.0f, 20.0f, -6.0f, 3, 1, 2, 0);
        P_UpdateParticleType(&waveSplashSmall, 77, 67, 93, 85, 72, 76, 74, 0, 7.0f, 20.0f, -1.351967f, 2, 1, 2, 0);
        P_UpdateParticleType(&waveFroth, 123, 124, 127, 97, 82, 84, 83, 0, 3.518987f, 20.505774f, 0.0f, 3, 1, 5, 0);
    }
}
