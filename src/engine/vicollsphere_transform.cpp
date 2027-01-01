// VICollSphere::Init: another sphere on its way, moved into the space of a matrix.
#include "vicollray.h"
#include "vicollide.h"

extern "C" float sqrtf(float x);

int VICollSphere::Init(const VICollSphere &sphere, const VIMatrix44 &m)
{
    VIVect4 at;
    VIVect4 direction;
    at = sphere.p0 * m;
    p0[0] = at[0];
    p0[1] = at[1];
    p0[2] = at[2];
    at = sphere.p1 * m;
    p1[0] = at[0];
    p1[1] = at[1];
    p1[2] = at[2];
    radius = sphere.radius * sqrtf(m.row[0][0] * m.row[0][0] + m.row[0][1] * m.row[0][1] + m.row[0][2] * m.row[0][2]);
    at[0] = sphere.origin[0];
    at[1] = sphere.origin[1];
    at[2] = sphere.origin[2];
    at[3] = 0.0f;
    direction = at * m;
    direction.Normalize();
    origin[0] = direction[0];
    origin[1] = direction[1];
    origin[2] = direction[2];
    Precalc();
    hitTime = sphere.hitTime;
    hitIndex = sphere.hitIndex;
    hitNormal = sphere.hitNormal;
    return 0;
}
