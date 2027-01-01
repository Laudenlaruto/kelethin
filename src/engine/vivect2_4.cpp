// srs/VIVect2: normalise, returning the old length.
#include "vimath.h"

extern "C" float sqrtf(float);

float VIVect2::NormalizeMagn()
{
    float m = x * x + y * y;
    if (m != 0.0f) {
        m = sqrtf(m);
        float s = 1.0f / m;
        x *= s;
        y *= s;
    }
    return m;
}
