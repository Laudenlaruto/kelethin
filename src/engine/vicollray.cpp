// srs/VICollRay: a segment used for collision queries.
#include "vicollray.h"

VICollRay::VICollRay()
{
}

float VICollRay::GetHitTime()
{
    return hitTime;
}

float VICollRay::GetHitDistance()
{
    return hitTime * length;
}

VIVect3 &VICollRay::GetHitNormal()
{
    return hitNormal;
}

VIVect3 VICollRay::GetHitPoint()
{
    return delta * hitTime + p0;
}

int VICollRay::Precalc()
{
    delta = p1;
    delta -= p0;
    dir = delta;
    length = dir.Magnitude();
    if (length != 0.0f) {
        invLength = 1.0f / length;
        dir *= invLength;
    } else {
        invLength = 0.0f;
    }
    return 0;
}

// NONMATCHING: 77/194 aligned, size 0x2f4 vs 0x308; retail starts n from hitNormal's loads before the dot product and
// schedules the adds differently (VIVect3 operators are worse: size 0x388). Slides the ray along the surface it hit (hitNormal): `v` is projected
// off the normal, the result and the ray's direction are made perpendicular and the rest of the segment is re-aimed
// from the hit point; returns 1 when it did.

int VICollRay::Init(const VICollRay &ray, const VIMatrix44 &m)
{
    VIVect4 at;
    VIVect4 direction;
    at = ray.p0 * m;
    p0[0] = at[0];
    p0[1] = at[1];
    p0[2] = at[2];
    at = ray.p1 * m;
    p1[0] = at[0];
    p1[1] = at[1];
    p1[2] = at[2];
    at[0] = ray.origin[0];
    at[1] = ray.origin[1];
    at[2] = ray.origin[2];
    at[3] = 0.0f;
    direction = at * m;
    direction.Normalize();
    origin[0] = direction[0];
    origin[1] = direction[1];
    origin[2] = direction[2];
    Precalc();
    hitTime = ray.hitTime;
    hitIndex = ray.hitIndex;
    hitNormal = ray.hitNormal;
    return 0;
}

int VICollRay::Init(const VIVect3 &a, const VIVect3 &b)
{
    p0 = a;
    p1 = b;
    Precalc();
    hitTime = 1.0f;
    hitNormal.Set(0.0f, 0.0f, 0.0f);
    hitIndex = -1;
    origin = dir;
    return 0;
}
