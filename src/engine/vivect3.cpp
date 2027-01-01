// srs/VIVect3: the Snowblind engine's float vector (most of it is inline in vimath.h).
#include "vimath.h"

VIVect3 &VIVect3::operator=(const VIVect3D &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    return *this;
}

float VIVect3::Magnitude() const
{
    return sqrtf(x * x + y * y + z * z);
}

// Makes the vector unit length; 0 (and unchanged) when it is the zero vector.
int VIVect3::Normalize()
{
    float m = x * x + y * y + z * z;
    if (m != 0.0f) {
        float r = 1.0f / sqrtf(m);
        x *= r;
        y *= r;
        z *= r;
        return 1;
    }
    return 0;
}

// Makes the vector unit length and returns its old length.
float VIVect3::NormalizeMagn()
{
    float m = x * x + y * y + z * z;
    if (m != 0.0f) {
        m = sqrtf(m);
        float r = 1.0f / m;
        x *= r;
        y *= r;
        z *= r;
    }
    return m;
}

float VIVect3::Distance(const VIVect3 &v) const
{
    VIVect3 d = *this - v;
    return sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
}

// The unit vector of heading h and pitch p (r, the roll, does not move it).
void VIVect3::HPR(float h, float p, float r)
{
    x = sinf(h) * cosf(p);
    y = -sinf(p);
    z = cosf(h) * cosf(p);
}

// Heading and pitch of the vector; no roll.
void VIVect3::HPR(float *h, float *p, float *r) const
{
    *h = atan2f(x, z);
    *p = -atan2f(y, sqrtf(x * x + z * z));
    *r = 0.0f;
}
