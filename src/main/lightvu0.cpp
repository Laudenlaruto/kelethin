// lightVU0StoppedProcessing (main/Light), on its own.
#include "light.h"
#include "vec.h"

// Once the vector unit stands still: puts down what it needs for the lights, and takes the brightness of the characters' lights into account.
void lightVU0StoppedProcessing()
{
    float lens[4];
    lightResetOptionalParams();
    float v = (float)(scene.pad34 + 0x800000);
    // PC64: the memory of the first vector unit
    float *vu0a = (float *)DEVICE(0x1100FFC0);
    vu0a[0] = v;
    vu0a[1] = v;
    vu0a[2] = v;
    vu0a[3] = 8388736.0f;
    float *vu0b = (float *)DEVICE(0x1100FFD0);
    vu0b[0] = 8388608.0f;
    vu0b[1] = 8388608.0f;
    vu0b[2] = 8388608.0f;
    vu0b[3] = 8388608.0f;
    *(float *)DEVICE(0x11010000 - 0x54) = worldCameraPos.z * 0.25f;
    float *m = worldCharViewMatrix;
    for (int i = 0; i < 4; i++)
        lens[i] = sqrtf(m[i] * m[i] + m[i + 4] * m[i + 4] + m[i + 8] * m[i + 8]);
    float k = globalCharLightScale;
    if (interfaceMode)
        k = 1.0f;
    int c;
// A part of a colour times k, kept within a byte.
#define SCALED(to, from) \
    if ((int)(k * (from)) > 255) \
        c = 255; \
    else \
        c = (int)(k * (from)); \
    if (c < 0) \
        c = 0; \
    to = c
    SCALED(scene.colA[0], scene.colC[0]);
    SCALED(scene.colA[1], scene.colC[1]);
    SCALED(scene.colA[2], scene.colC[2]);
    SCALED(scene.colA[3], scene.colC[3]);
    SCALED(scene.colB[0], scene.ambient[0]);
    SCALED(scene.colB[1], scene.ambient[1]);
    SCALED(scene.colB[2], scene.ambient[2]);
    SCALED(scene.colB[3], scene.ambient[3]);
#undef SCALED
    lightResetOptionalParams();
}
