// VIEffectVolume::PrepareBillboardTransform.
#define VIMATRIX44_CTOR
#define VIMATRIX44_COPY
#include "vieffectvolume.h"

VIMatrix44 VIEffectVolume::PrepareBillboardTransform(const VIMatrix44 &modelView, const VIMatrix44 &view, VIMatrix44 *result)
{
    VIMatrix44 m(view);
    m.row[3].x = m.row[3].y = m.row[3].z = 0.0f;
    VIVect3 scale;
    scale[0] = 1.0f / sqrtf(m.row[0][0] * m.row[0][0] + m.row[0][1] * m.row[0][1] + m.row[0][2] * m.row[0][2]);
    scale[1] = 1.0f / sqrtf(m.row[1][0] * m.row[1][0] + m.row[1][1] * m.row[1][1] + m.row[1][2] * m.row[1][2]);
    scale[2] = 1.0f / sqrtf(m.row[2][0] * m.row[2][0] + m.row[2][1] * m.row[2][1] + m.row[2][2] * m.row[2][2]);
    m.row[0][0] = m.row[0][0] * scale[0];
    m.row[0][1] = m.row[0][1] * scale[0];
    m.row[0][2] = m.row[0][2] * scale[0];
    m.row[1][0] = m.row[1][0] * scale[1];
    m.row[1][1] = m.row[1][1] * scale[1];
    m.row[1][2] = m.row[1][2] * scale[1];
    m.row[2][0] = m.row[2][0] * scale[2];
    m.row[2][1] = m.row[2][1] * scale[2];
    m.row[2][2] = m.row[2][2] * scale[2];
    VIMatrix44 unused;
    result->Mul(modelView, m);
    return m;
}
