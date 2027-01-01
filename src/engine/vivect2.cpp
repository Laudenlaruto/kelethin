// VIVect2: out-of-line 2-D vector math.
#include "vimath.h"

int VIVect2::Normalize()
{
    float d = x * x + y * y;
    if (d != 0.0f) {
        float s = 1.0f / sqrtf(d);
        x *= s;
        y *= s;
        return 1;
    }
    return 0;
}

float VIVect2::Distance(const VIVect2 &v) const
{
    VIVect2 d = *this - v;
    return sqrtf(d.x * d.x + d.y * d.y);
}
