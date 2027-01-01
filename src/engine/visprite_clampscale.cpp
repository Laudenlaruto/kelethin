// Sprites whose marker keeps a size of its own: a matrix that shrinks is held at a quarter.
#include "vimath.h"
#include "visprite.h"

int VIPointSprite::ClampScale(VIMatrix44 &m)
{
    VIVect3 scale;
    scale[0] = 1.0f / sqrtf(m.row[0][0] * m.row[0][0] + m.row[0][1] * m.row[0][1] + m.row[0][2] * m.row[0][2]);
    scale[1] = 1.0f / sqrtf(m.row[1][0] * m.row[1][0] + m.row[1][1] * m.row[1][1] + m.row[1][2] * m.row[1][2]);
    scale[2] = 1.0f / sqrtf(m.row[2][0] * m.row[2][0] + m.row[2][1] * m.row[2][1] + m.row[2][2] * m.row[2][2]);
    if (scale[0] < 0.25f) {
        m.row[0][0] = m.row[0][0] * scale[0] * 4.0f;
        m.row[0][1] = m.row[0][1] * scale[0] * 4.0f;
        m.row[0][2] = m.row[0][2] * scale[0] * 4.0f;
    }
    if (scale[1] < 0.25f) {
        m.row[1][0] = m.row[1][0] * scale[1] * 4.0f;
        m.row[1][1] = m.row[1][1] * scale[1] * 4.0f;
        m.row[1][2] = m.row[1][2] * scale[1] * 4.0f;
    }
    if (scale[2] < 0.25f) {
        m.row[2][0] = m.row[2][0] * scale[2] * 4.0f;
        m.row[2][1] = m.row[2][1] * scale[2] * 4.0f;
        m.row[2][2] = m.row[2][2] * scale[2] * 4.0f;
    }
    return 0;
}

int VIStreamAudioSprite::ClampScale(VIMatrix44 &m)
{
    VIVect3 scale;
    scale[0] = 1.0f / sqrtf(m.row[0][0] * m.row[0][0] + m.row[0][1] * m.row[0][1] + m.row[0][2] * m.row[0][2]);
    scale[1] = 1.0f / sqrtf(m.row[1][0] * m.row[1][0] + m.row[1][1] * m.row[1][1] + m.row[1][2] * m.row[1][2]);
    scale[2] = 1.0f / sqrtf(m.row[2][0] * m.row[2][0] + m.row[2][1] * m.row[2][1] + m.row[2][2] * m.row[2][2]);
    if (scale[0] < 0.25f) {
        m.row[0][0] = m.row[0][0] * scale[0] * 4.0f;
        m.row[0][1] = m.row[0][1] * scale[0] * 4.0f;
        m.row[0][2] = m.row[0][2] * scale[0] * 4.0f;
    }
    if (scale[1] < 0.25f) {
        m.row[1][0] = m.row[1][0] * scale[1] * 4.0f;
        m.row[1][1] = m.row[1][1] * scale[1] * 4.0f;
        m.row[1][2] = m.row[1][2] * scale[1] * 4.0f;
    }
    if (scale[2] < 0.25f) {
        m.row[2][0] = m.row[2][0] * scale[2] * 4.0f;
        m.row[2][1] = m.row[2][1] * scale[2] * 4.0f;
        m.row[2][2] = m.row[2][2] * scale[2] * 4.0f;
    }
    return 0;
}
