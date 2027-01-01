// VIVect4: out-of-line lengths and distances.
#define VIVECT4_PROJECT
#include "vimath.h"
#include "vivect4_vu0.h"

float VIVect4::Magnitude() const
{
    return sqrtf(x * x + y * y + z * z + w * w);
}

float VIVect4::Distance(const VIVect4 &v) const
{
    VIVect4 d = *this - v;
    return sqrtf(d.x * d.x + d.y * d.y + d.z * d.z + d.w * d.w);
}

float VIVect4::DistanceSquared(const VIVect4 &v) const
{
    VIVect4 d = *this - v;
    return d.x * d.x + d.y * d.y + d.z * d.z + d.w * d.w;
}

// Scales the vector to length 1, but not the zero vector. The length it had.
float VIVect4::NormalizeMagn()
{
    float length = x * x + y * y + z * z + w * w;
    if (length != 0.0f) {
        length = sqrtf(length);
        float r = 1.0f / length;
        x *= r;
        y *= r;
        z *= r;
        w *= r;
    }
    return length;
}

// Scales the vector to length 1. 0 for the zero vector, which is left as it is.
int VIVect4::Normalize()
{
    float length = x * x + y * y + z * z + w * w;
    if (length != 0.0f) {
        float r = 1.0f / sqrtf(length);
        ScaleVector(*this, *this, r);
        return 1;
    }
    return 0;
}
