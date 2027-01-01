// libvu0's functions (assembly in the original, src/lib/sce/README.md), written for a PC.
#define VIVECT4_PROJECT
#include "vimath.h"
#include "vivect4_vu0.h"

extern "C" void sceVu0ApplyMatrix(float *out, const VIMatrix44 &m, float *v)
{
    VIVect4 result;
    TransformVector(result, m, VIVect4(v[0], v[1], v[2], v[3]));
    for (int i = 0; i < 4; i++)
        out[i] = result[i];
}
