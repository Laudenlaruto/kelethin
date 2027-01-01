// srs/VICollSphere: setting up a sphere to sweep.
#include "vimath.h"
#include "vicollide.h"

int VICollSphere::Init(VIVect3 &from, VIVect3 &to, float r)
{
    p0 = from;
    p1 = to;
    radius = r;
    Precalc();
    hitTime = 1.0f;
    hitNormal.Set(0.0f, 0.0f, 0.0f);
    hitIndex = -1;
    origin = dir;
    return 0;
}
