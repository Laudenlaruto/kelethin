// Small accessors of srs/VIEnvRay.
#include "vienvray.h"

class VIVect3;

float VIEnvRay::GetHitTime() const
{
    return hit;
}

int VIEnvRay::Collide(unsigned int a0, float a1, VIVect3 &a2)
{
    return (a0 & flags) != 0;
}

int VITransEnvRay::Collide(unsigned int mask, float t, VIVect3 &out)
{
    return first == 0;
}
