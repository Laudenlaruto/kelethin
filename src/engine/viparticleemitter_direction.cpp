// VIParticleEmitter::SetDirection: turned so that its axis points along a vector.
#include "viparticlesystem.h"

extern "C" float fabsf(float x);

static inline float dot(const VIVect3 &a, const VIVect3 &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

void VIParticleEmitter::SetDirection(const VIVect3 &direction)
{
    VIVect3 right;
    VIVect3 up(0.0f, 1.0f, 0.0f);
    VIVect3 ahead;
    if (fabsf(dot(direction, up)) > 0.999f)
        up = VIVect3(0.0f, 0.0f, 1.0f);
    right = up ^ direction;
    up = direction ^ right;
    ahead = direction;
    right.Normalize();
    up.Normalize();
    ahead.Normalize();
    VIMatrix33 matrix;
    float *m = (float *)&matrix;
    m[0] = right.x;
    m[1] = right.y;
    m[2] = right.z;
    m[3] = up.x;
    m[4] = up.y;
    m[5] = up.z;
    m[6] = ahead.x;
    m[7] = ahead.y;
    m[8] = ahead.z;
    SetDirection(matrix);
}
