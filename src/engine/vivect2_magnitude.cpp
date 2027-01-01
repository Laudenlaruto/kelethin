// VIVect2 length.
#include "vimath.h"

extern "C" float sqrtf(float x);

float VIVect2::Magnitude() const
{
    return sqrtf(x * x + y * y);
}
