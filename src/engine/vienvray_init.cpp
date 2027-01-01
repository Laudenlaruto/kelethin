// VIEnvRay: a ray from one point to another, and where it hit.
#include "vienvray.h"

int VIEnvRay::Init(const VIVect3 &from, const VIVect3 &to, unsigned int newFlags)
{
    start = from;
    end = to;
    direction = end;
    direction -= start;
    length = direction.NormalizeMagn();
    if (length != 0.0f)
        invLength = 1.0f / length;
    else
        invLength = 0.0f;
    flags = newFlags;
    f30 = 0;
    first = 1;
    hit = 1.0f;
    return 0;
}

VIVect3 VIEnvRay::GetHitPoint() const
{
    VIVect3 to = end - start;
    return VIVect3(to.x * hit + start.x, to.y * hit + start.y, to.z * hit + start.z);
}
