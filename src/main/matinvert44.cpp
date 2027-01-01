// matInvert(Matrix44 *, Matrix44 *) (main/evalHermite3D), on its own.
#include "math3d.h"
#include "gameobject.h"
#include "vec.h"

static inline void matSetIdentity(Matrix44 *m)
{
    float zero = 0.0f;
    float one = 1.0f;
    float *o = m->m;
    o[0] = one;
    o[1] = zero;
    o[2] = zero;
    o[3] = zero;
    o[4] = zero;
    o[5] = one;
    o[6] = zero;
    o[7] = zero;
    o[8] = zero;
    o[9] = zero;
    o[10] = one;
    o[11] = zero;
    o[12] = zero;
    o[13] = zero;
    o[14] = zero;
    o[15] = one;
}

// *out is the inverse of *in (Gauss and Jordan, the largest of a column first), or the identity when it has none.
void matInvert(Matrix44 *out, Matrix44 *in)
{
    Matrix44 a = *in;
    matSetIdentity(out);
    int i, j, k;
    for (i = 0; i != 4; i++) {
        int best = i;
        float pivot = a.m[i * 4 + i];
        for (j = i + 1; j != 4; j++) {
            if (fabsf(a.m[i * 4 + j]) > fabsf(pivot)) {
                pivot = a.m[i * 4 + j];
                best = j;
            }
        }
        if (best != i) {
            for (j = 0; j != 4; j++) {
                float t = out->m[j * 4 + i];
                out->m[j * 4 + i] = out->m[j * 4 + best];
                out->m[j * 4 + best] = t;
                t = a.m[j * 4 + i];
                a.m[j * 4 + i] = a.m[j * 4 + best];
                a.m[j * 4 + best] = t;
            }
        }
        if (fabsf(pivot) <= 0.0001f) {
            matSetIdentity(out);
            return;
        }
        float part = 1.0f / pivot;
        for (j = 0; j != 4; j++) {
            a.m[j * 4 + i] *= part;
            out->m[j * 4 + i] *= part;
        }
        for (j = 0; j != 4; j++) {
            if (j == i)
                continue;
            float f = a.m[i * 4 + j];
            for (k = 0; k != 4; k++) {
                a.m[k * 4 + j] -= a.m[k * 4 + i] * f;
                out->m[k * 4 + j] -= out->m[k * 4 + i] * f;
            }
        }
    }
}
